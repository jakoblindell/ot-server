/**
 * Tibia GIMUD Server - a free and open-source MMORPG server emulator
 * Copyright (C) 2019 Sabrehaven and Mark Samman <mark.samman@gmail.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */

#ifndef FS_CONNECTION_H_FC8E1B4392D24D27A2F129D8B93A6348
#define FS_CONNECTION_H_FC8E1B4392D24D27A2F129D8B93A6348

#include <unordered_set>

#include "networkmessage.h"

static constexpr int32_t CONNECTION_WRITE_TIMEOUT = 30;
static constexpr int32_t CONNECTION_READ_TIMEOUT = 30;

class Protocol;
typedef std::shared_ptr<Protocol> Protocol_ptr;
class OutputMessage;
typedef std::shared_ptr<OutputMessage> OutputMessage_ptr;
class Connection;
typedef std::shared_ptr<Connection> Connection_ptr;
typedef std::weak_ptr<Connection> ConnectionWeak_ptr;
class ServiceBase;
typedef std::shared_ptr<ServiceBase> Service_ptr;
class ServicePort;
typedef std::shared_ptr<ServicePort> ServicePort_ptr;
typedef std::shared_ptr<const ServicePort> ConstServicePort_ptr;

class ConnectionManager
{
	public:
		static ConnectionManager& getInstance() {
			static ConnectionManager instance;
			return instance;
		}

		Connection_ptr createConnection(boost::asio::io_service& io_service, ConstServicePort_ptr servicePort);
		void releaseConnection(const Connection_ptr& connection);
		void closeAll();

	protected:
		ConnectionManager() = default;

		std::unordered_set<Connection_ptr> connections;
		std::mutex connectionManagerLock;
};

class Connection : public std::enable_shared_from_this<Connection>
{
	public:
		// non-copyable
		Connection(const Connection&) = delete;
		Connection& operator=(const Connection&) = delete;

		enum ConnectionState_t {
			CONNECTION_STATE_OPEN,
			CONNECTION_STATE_CLOSED,
		};

		enum { FORCE_CLOSE = true };

		Connection(boost::asio::io_service& io_service,
		           ConstServicePort_ptr service_port) :
			readTimer(io_service),
			writeTimer(io_service),
			service_port(std::move(service_port)),
			socket(io_service) {
			connectionState = CONNECTION_STATE_OPEN;
			receivedFirst = false;
			packetsSent = 0;
			timeConnected = time(nullptr);
		}
		~Connection();

		friend class ConnectionManager;

		void close(bool force = false);
		// A browser client (WebSocket transport) rather than a classic one
		bool isWebSocketConnection() const {
			return isWebSocket;
		}
		bool isClosed() {
			std::lock_guard<std::recursive_mutex> lockClass(connectionLock);
			return connectionState != CONNECTION_STATE_OPEN;
		}
		// Used by protocols that require server to send first
		void accept(Protocol_ptr protocol);
		void accept();

		void send(const OutputMessage_ptr& msg);

		uint32_t getIP();

		// Whether ip (network byte order) may supply X-Forwarded-For
		static bool isTrustedProxy(uint32_t ip);
		// The number a client address (text) is kept under; see connection.cpp
		static uint32_t addressKey(const std::string& text);

		// The client's IPv6 address forwarded by a trusted proxy, if it had
		// one (getIP() returns its key)
		std::string getForwardedIPv6() {
			std::lock_guard<std::recursive_mutex> lockClass(connectionLock);
			return forwardedIPv6;
		}

	private:
		using ReadHandler = std::function<void(const boost::system::error_code&)>;

		void readBytes(uint8_t* buffer, size_t size, ReadHandler handler);
		void readWebSocketFrames();
		void releaseWebSocketRead();
		bool parseWebSocketFrames();
		void parseWebSocketHandshake(const boost::system::error_code& error);
		void onWebSocketHandshakeSent(const boost::system::error_code& error);
		void readFirstHeader();

		void parseHeader(const boost::system::error_code& error);
		void parsePacket(const boost::system::error_code& error);

		void onWriteOperation(const boost::system::error_code& error);

		static void handleTimeout(ConnectionWeak_ptr connectionWeak, const boost::system::error_code& error);

		void closeSocket();
		void internalSend(const OutputMessage_ptr& msg);

		boost::asio::ip::tcp::socket& getSocket() {
			return socket;
		}
		friend class ServicePort;

		NetworkMessage msg;

		boost::asio::deadline_timer readTimer;
		boost::asio::deadline_timer writeTimer;

		std::recursive_mutex connectionLock;

		std::list<OutputMessage_ptr> messageQueue;

		ConstServicePort_ptr service_port;
		Protocol_ptr protocol;

		boost::asio::ip::tcp::socket socket;

		time_t timeConnected;
		uint32_t packetsSent;

		bool connectionState;
		bool receivedFirst;

		// WebSocket transport (browser clients). Detected from the first bytes
		// of the connection; the protocols above only ever see plain packets.
		bool isWebSocket = false;
		boost::asio::streambuf wsInput{256 * 1024}; // raw bytes read from the socket (capped)
		std::vector<uint8_t> wsPayload;          // decoded payload not yet consumed
		size_t wsPayloadPos = 0;
		uint8_t* wsReadBuffer = nullptr;         // pending readBytes request
		size_t wsReadSize = 0;
		ReadHandler wsReadHandler;
		std::string wsResponse;
		uint8_t wsFrameHeader[4];
		// Set once a trusted proxy has forwarded the client's address: getIP()
		// then returns forwardedIP, its addressKey() (0 when the proxy sent
		// something that is not an address)
		bool hasForwardedIP = false;
		uint32_t forwardedIP = 0;
		std::string forwardedIPv6;
};

#endif
