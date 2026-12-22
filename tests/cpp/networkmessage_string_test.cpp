// NetworkMessage::addString (src/networkmessage.h) never leaves a message
// without its string: one too long is cut to fit (ot-server#144).
//
//   g++ -std=c++17 -I src tests/cpp/networkmessage_string_test.cpp -o /tmp/t && /tmp/t
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>

#include "networkmessage.h"

static int failures = 0;

static void check(bool ok, const std::string& what)
{
	std::cout << (ok ? "PASS " : "FAIL ") << what << std::endl;
	if (!ok) {
		++failures;
	}
}

// The test reads back what was written, from where writing starts
struct TestMessage : NetworkMessage
{
	void rewind() { info.length = info.position; info.position = INITIAL_BUFFER_POSITION; }
	size_t position() const { return info.position; }
	// (getString is in networkmessage.cpp, with the server around it)
	std::string readString()
	{
		uint16_t length = get<uint16_t>();
		std::string value(reinterpret_cast<const char*>(buffer) + info.position, length);
		info.position += length;
		return value;
	}
};

int main()
{
	{
		TestMessage msg;
		msg.addString("hello");
		msg.addByte(0x42);
		msg.rewind();
		check(msg.readString() == "hello" && msg.getByte() == 0x42, "a short string is written whole");
	}
	{
		TestMessage msg;
		std::string text(NetworkMessage::MAX_STRING_LENGTH, 'a');
		msg.addString(text);
		msg.rewind();
		check(msg.readString() == text, "a string of exactly MAX_STRING_LENGTH is written whole");
	}
	{
		TestMessage msg;
		msg.addString(std::string(10000, 'b'));
		msg.addByte(0x42);
		msg.rewind();
		std::string read = msg.readString();
		check(read == std::string(NetworkMessage::MAX_STRING_LENGTH, 'b'), "a longer string is cut to MAX_STRING_LENGTH");
		check(msg.getByte() == 0x42, "what comes after a cut string is read as itself");
	}
	{
		// 'é' is two bytes in UTF-8: the cut must not fall between them
		TestMessage msg;
		std::string text(NetworkMessage::MAX_STRING_LENGTH - 1, 'c');
		text += "\xC3\xA9";
		text += "tail";
		msg.addString(text);
		msg.rewind();
		std::string read = msg.readString();
		check(read == std::string(NetworkMessage::MAX_STRING_LENGTH - 1, 'c'), "a cut does not split a UTF-8 character");
	}
	{
		// a message almost full: the string gets the room that is left
		TestMessage msg;
		for (int i = 0; i < 2; ++i) {
			msg.addString(std::string(NetworkMessage::MAX_STRING_LENGTH, 'd'));
		}
		size_t before = msg.position();
		msg.addString(std::string(NetworkMessage::MAX_STRING_LENGTH, 'e'));
		size_t after = msg.position();
		msg.rewind();
		msg.readString();
		msg.readString();
		std::string read = msg.readString();
		check(read.size() == after - before - 2 && read.size() < NetworkMessage::MAX_STRING_LENGTH && !read.empty(),
		      "a string cut to the room left in the message (" + std::to_string(read.size()) + " bytes)");
		check(read.find_first_not_of('e') == std::string::npos, "the cut string holds the string's own bytes");
	}
	{
		// a full message: nothing more can be written, and nothing half
		TestMessage msg;
		while (msg.position() + 3 <= NetworkMessage::MAX_BODY_LENGTH) {
			msg.addString(std::string(NetworkMessage::MAX_STRING_LENGTH, 'f'));
		}
		size_t before = msg.position();
		msg.addString("more");
		check(msg.position() == before, "a full message gets nothing, not a length without its bytes");
	}

	std::cout << (failures == 0 ? "ALL PASS" : "FAILED") << std::endl;
	return failures == 0 ? 0 : 1;
}
