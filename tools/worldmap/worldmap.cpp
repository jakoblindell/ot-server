// Writes the whole world as a minimap file of the client (OTMM), for the
// "Show the full map" setting (ot-server#173):
//   worldmap <map.otbm> <items.srv> <Tibia.dat> <out.otmm>
// Built and run by the Dockerfile; deploy/world-map.sh puts the result where
// the website serves it.
//
// Each square gets what the client writes for a square it has seen
// (otclient's Minimap::updateTile): the map colour of the top item that is
// not loose, whether it can be walked on, and the ground's speed.
#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <string>
#include <tuple>
#include <unordered_map>
#include <vector>

#include <zlib.h>

namespace {

using Bytes = std::vector<uint8_t>;

Bytes readFile(const std::string& name)
{
	std::ifstream in(name, std::ios::binary);
	if (!in) {
		throw std::runtime_error("cannot open " + name);
	}
	return Bytes(std::istreambuf_iterator<char>(in), {});
}

uint16_t u16(const Bytes& data, size_t at)
{
	return data.at(at) | (data.at(at + 1) << 8);
}

// --- Tibia.dat (the 7.80-8.54 format) ---------------------------------------

struct Look {
	// where the client stacks it: ground, border, bottom, top, or loose
	enum Layer { Ground, Border, Bottom, Top, Loose } layer = Loose;
	uint16_t speed = 0;
	uint8_t color = 0;
	bool notWalkable = false;
	bool notPathable = false;
};

std::vector<Look> readLooks(const std::string& name)
{
	const Bytes dat = readFile(name);
	const uint16_t last = u16(dat, 4);
	std::vector<Look> looks(last + 1);
	size_t at = 12;
	for (uint32_t id = 100; id <= last; ++id) {
		Look& look = looks[id];
		bool border = false, bottom = false, top = false, ground = false;
		for (uint8_t flag; (flag = dat.at(at++)) != 0xFF;) {
			switch (flag) {
				case 0: ground = true; look.speed = u16(dat, at); at += 2; break;
				case 1: border = true; break;
				case 2: bottom = true; break;
				case 3: top = true; break;
				case 9: case 10: case 26: case 30: at += 2; break;
				case 13: look.notWalkable = true; break;
				case 16: look.notPathable = true; break;
				case 22: case 25: at += 4; break;
				case 29: look.color = static_cast<uint8_t>(u16(dat, at)); at += 2; break;
				default:
					if (flag > 31) {
						throw std::runtime_error("unknown attribute in " + name);
					}
			}
		}
		look.layer = ground ? Look::Ground : border ? Look::Border : bottom ? Look::Bottom : top ? Look::Top : Look::Loose;

		const uint32_t width = dat.at(at), height = dat.at(at + 1);
		at += 2;
		if (width > 1 || height > 1) {
			++at;
		}
		uint32_t sprites = width * height;
		for (int i = 0; i < 5; ++i) {
			sprites *= dat.at(at++);
		}
		at += sprites * 2;
	}
	return looks;
}

// --- items.srv: items the server shows as another one -----------------------

std::unordered_map<uint16_t, uint16_t> readDisguises(const std::string& name)
{
	std::ifstream in(name);
	if (!in) {
		throw std::runtime_error("cannot open " + name);
	}
	std::unordered_map<uint16_t, uint16_t> disguises;
	int id = 0;
	bool disguised = false;
	for (std::string line; std::getline(in, line);) {
		std::transform(line.begin(), line.end(), line.begin(), [](unsigned char c) { return std::tolower(c); });
		if (line.rfind("typeid", 0) == 0) {
			id = std::stoi(line.substr(line.find('=') + 1));
			disguised = false;
		} else if (line.rfind("flags", 0) == 0) {
			disguised = line.find("disguise") != std::string::npos;
		} else if (line.rfind("attributes", 0) == 0 && disguised) {
			const size_t at = line.find("disguisetarget=");
			if (at != std::string::npos) {
				disguises[id] = std::stoi(line.substr(at + 15));
			}
		}
	}
	return disguises;
}

// --- The client's minimap ---------------------------------------------------

constexpr int BLOCK = 64;

#pragma pack(push, 1)
struct Square {
	// (nothing here: what the client keeps for an empty square it has seen)
	uint8_t flags = 2 | 4;
	uint8_t color = 255;
	uint8_t speed = 10;
};
#pragma pack(pop)

using Block = std::array<Square, BLOCK * BLOCK>;
std::map<std::tuple<int, int, int>, Block> blocks; // z, y, x

Square makeSquare(const std::vector<const Look*>& things)
{
	Square square;
	square.flags = 1;
	square.speed = 10;
	bool ground = false, notWalkable = false, notPathable = false;
	int layer = -1;
	for (const Look* look : things) {
		if (look->layer == Look::Ground) {
			ground = true;
			square.speed = std::min((look->speed + 9) / 10, 255);
		}
		notWalkable |= look->notWalkable;
		notPathable |= look->notPathable;
		// the last one of the highest layer with a colour
		if (look->layer != Look::Loose && look->color != 0 && look->layer >= layer) {
			layer = look->layer;
			square.color = look->color;
		}
	}
	if (notWalkable || !ground) {
		square.flags |= 4;
	}
	if (notPathable) {
		square.flags |= 2;
	}
	return square;
}

// --- The world (OTBM: see src/iomap.cpp) ------------------------------------

constexpr uint8_t ESCAPE = 0xFD, START = 0xFE, END = 0xFF;
constexpr uint8_t TILE_AREA = 4, TILE = 5, ITEM = 6, HOUSETILE = 14;
constexpr uint8_t ATTR_TILE_FLAGS = 3, ATTR_ITEM = 9;

class World
{
	public:
		World(const Bytes& data, const std::vector<Look>& looks, const std::unordered_map<uint16_t, uint16_t>& disguises) :
			data(data), looks(looks), disguises(disguises) {}

		void read()
		{
			at = 4;
			if (next() != START) {
				throw std::runtime_error("not a map file");
			}
			node(0);
		}

		size_t squares = 0;

	private:
		uint8_t next() { return data.at(at++); }

		void add(uint16_t id)
		{
			const auto it = disguises.find(id);
			if (it != disguises.end()) {
				id = it->second;
			}
			if (id >= 100 && id < looks.size()) {
				things.push_back(&looks[id]);
			}
		}

		void node(uint8_t parent)
		{
			const uint8_t type = next();
			Bytes props;
			int x = 0, y = 0;
			bool started = false;
			const auto begin = [&]() {
				if (started) {
					return;
				}
				started = true;
				if (type == TILE_AREA) {
					baseX = u16(props, 0);
					baseY = u16(props, 2);
					baseZ = props.at(4);
				} else if (type == TILE || type == HOUSETILE) {
					things.clear();
					x = baseX + props.at(0);
					y = baseY + props.at(1);
					size_t i = type == HOUSETILE ? 6 : 2;
					while (i < props.size()) {
						const uint8_t attribute = props[i++];
						if (attribute == ATTR_TILE_FLAGS) {
							i += 4;
						} else if (attribute == ATTR_ITEM) {
							add(u16(props, i));
							i += 2;
						} else {
							throw std::runtime_error("unknown attribute of a square");
						}
					}
				} else if (type == ITEM && (parent == TILE || parent == HOUSETILE)) {
					// (not what is inside a container)
					add(u16(props, 0));
				}
			};

			for (;;) {
				const uint8_t byte = next();
				if (byte == ESCAPE) {
					props.push_back(next());
				} else if (byte == START) {
					begin();
					node(type);
				} else if (byte == END) {
					begin();
					break;
				} else {
					props.push_back(byte);
				}
			}

			if ((type == TILE || type == HOUSETILE) && !things.empty()) {
				blocks[{baseZ, y / BLOCK, x / BLOCK}][(y % BLOCK) * BLOCK + x % BLOCK] = makeSquare(things);
				++squares;
			}
		}

		const Bytes& data;
		const std::vector<Look>& looks;
		const std::unordered_map<uint16_t, uint16_t>& disguises;
		size_t at = 0;
		int baseX = 0, baseY = 0, baseZ = 0;
		std::vector<const Look*> things;
};

void write(const std::string& name)
{
	std::ofstream out(name, std::ios::binary);
	const auto add = [&out](uint32_t value, int bytes) {
		for (int i = 0; i < bytes; ++i) {
			out.put(static_cast<char>(value >> (i * 8)));
		}
	};
	const std::string description = "OTMM 1.0";
	add(0x4D4d544F, 4);
	add(4 + 2 + 2 + 4 + 2 + description.size(), 2); // where the blocks start
	add(1, 2); // version
	add(0, 4); // flags
	add(description.size(), 2);
	out << description;

	Bytes packed(compressBound(sizeof(Block)));
	for (const auto& [position, block] : blocks) {
		const auto& [z, y, x] = position;
		add(x * BLOCK, 2);
		add(y * BLOCK, 2);
		add(z, 1);
		uLongf size = packed.size();
		if (compress2(packed.data(), &size, reinterpret_cast<const uint8_t*>(block.data()), sizeof(Block), 9) != Z_OK) {
			throw std::runtime_error("cannot compress");
		}
		add(size, 2);
		out.write(reinterpret_cast<const char*>(packed.data()), size);
	}
	// the end: no position
	add(0xFFFF, 2);
	add(0xFFFF, 2);
	add(0xFF, 1);
	if (!out.flush()) {
		throw std::runtime_error("cannot write " + name);
	}
}

}

int main(int argc, char** argv)
{
	if (argc != 5) {
		std::cerr << "usage: worldmap <map.otbm> <items.srv> <Tibia.dat> <out.otmm>\n";
		return 2;
	}
	try {
		const auto looks = readLooks(argv[3]);
		const auto disguises = readDisguises(argv[2]);
		const Bytes data = readFile(argv[1]);
		World world(data, looks, disguises);
		world.read();
		write(argv[4]);
		std::cout << "world map: " << world.squares << " squares in " << blocks.size() << " blocks\n";
	} catch (const std::exception& e) {
		std::cerr << "worldmap: " << e.what() << '\n';
		return 1;
	}
	return 0;
}
