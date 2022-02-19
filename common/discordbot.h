#ifndef DISCORDBOT_H
#define DISCORDBOT_H

#define CPPHTTPLIB_OPENSSL_SUPPORT
#include "http/httplib.h"
#include "json/json.h"
#include "types.h"
//#include "../../common/string_util.h"
#include "../common/eqemu_logsys.h"
#include "discordbot_config.h"

namespace DiscordBot
{
  static void SendDiscordMessage(std::string token, Channel channel, const std::string &Message)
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
    body["content"] = Message;

    std::stringstream ss;
		ss << body;

    std::string path;
    switch (channel)
    {
    case Channel::YellowText:
      path = YellowTextChannel;
      break;
    case Channel::ItemDiscovery:
      path = ItemDiscoveryChannel;
      break;
    case Channel::OOC:
      path = OOCChannel;
      break;
    case Channel::WorldEmote:
      path = WorldEmoteChannel;
	  break;
    default:
      return; // no valid channel, dont send http
    }

    // Result Post(const char *path, const Headers &headers, const std::string &body, const char *content_type);
    auto res = cli.Post(path.c_str(), headers, ss.str(), "application/json");
    //LogInfo("DiscordBot: Status ({}) for Channel ({}) Message: {}", (uint32)(res->status), (uint32)channel, Message.c_str());
  }
}

#endif
