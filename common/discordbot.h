#ifndef DISCORDBOT_H
#define DISCORDBOT_H

#define CPPHTTPLIB_OPENSSL_SUPPORT
#include "http/httplib.h"
#include "json/json.h"
#include "types.h"
#include "../../common/string_util.h"
#include "../common/eqemu_logsys.h"
//#include "discordbot_config.h"
#include "../common/discordbot_config.h"

namespace DiscordBot
{
	static void SendDiscordMessage(std::string token, Channel channel, const std::string &Message, Color color = DiscordBot::Color::Default)
	{
		httplib::Client cli("https://discordapp.com:443");
		//httplib::Client cli("https://127.0.0.1:9000");
		//cli.enable_server_certificate_verification(false);
		cli.set_connection_timeout(0, 5000000); // 5 sec
		cli.set_read_timeout(5, 0); // 5 seconds
		cli.set_write_timeout(5, 0); // 5 seconds

		httplib::Headers headers;
		headers.insert(std::make_pair("Authorization", token));
		headers.insert(std::make_pair("User-Agent", UserAgent));
		Json::Value body;

		// Color
		switch (color)
		{
		case Color::Grey:
			body["content"] = StringFormat("```diff\n---%s\n```", Message.c_str());
			break;
		case Color::Green:
			body["content"] = StringFormat("```diff\n+%s\n```", Message.c_str());
			break;
		case Color::Red:
			body["content"] = StringFormat("```diff\n-%s\n```", Message.c_str());
			break;
		case Color::Blue:
			body["content"] = StringFormat("```yaml\n%s\n```", Message.c_str());
			break;
		case Color::Box:
			body["content"] = StringFormat("```\n%s\n```", Message.c_str());
			break;
		case Color::Default:
		default:
			body["content"] = Message;
			break;
		}

		std::stringstream ss;
			ss << body;

		std::string path;
		switch (channel)
		{
		case Channel::ItemDiscovery:
			path = ItemDiscoveryChannel;
			break;
		case Channel::OOC:
			path = OOCChannel;
			break;
		case Channel::WorldEmote:
			path = WorldEmoteChannel;
			break;
		case Channel::Cheat:
			path = CheatersChannel;
			break;
		case Channel::ServerInfo:
			path = ServerInfoChannel;
			break;
		default:
			return; // no valid channel, dont send http
		}

		// Result Post(const char *path, const Headers &headers, const std::string &body, const char *content_type);
		auto res = cli.Post(path.c_str(), headers, ss.str(), "application/json");
	}
}

#endif
