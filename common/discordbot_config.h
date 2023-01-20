#ifndef DISCORDBOT_CONFIG_H
#define DISCORDBOT_CONFIG_H
#include "types.h"
//#include "../../common/string_util.h"
//#include "../common/eqemu_logsys.h"

namespace DiscordBot
{
  constexpr char BotAuthorization[] = "Bot ";
  constexpr char UserAgent[] = "PoDBot (http://vztz.org, v0.1)";
  constexpr char ItemDiscoveryChannel[] = "/api/channels/1042535963211087932/messages";
  constexpr char OOCChannel[] = "/api/channels/1065657713108996206/messages";
  constexpr char WorldEmoteChannel[] = "/api/channels/935370474345611365/messages";
  constexpr char CheatersChannel[] = "/api/channels/1059660197502664835/messages";
  constexpr char ServerInfoChannel[] = "/api/channels/1061154610347266108/messages";

  enum class Channel : uint32
  {
      ItemDiscovery,
      OOC,
      WorldEmote,
	  Cheat,
	  ServerInfo
  };

  enum class Color : uint32
  {
	  Default,
	  Grey,
	  Green,
	  Red,
	  Blue,
	  Box
  };
}
#endif
