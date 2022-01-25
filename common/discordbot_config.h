#ifndef DISCORDBOT_CONFIG_H
#define DISCORDBOT_CONFIG_H
#include "types.h"
//#include "../../common/string_util.h"
//#include "../common/eqemu_logsys.h"

namespace DiscordBot
{
  constexpr char BotAuthorization[] = "Bot OTMzOTM5NTYyMjI3NTkzMjM2.Yeo0_w.SHgQ3UQtPcPmT2WGmLSr_DVcUN4";
  constexpr char UserAgent[] = "PoDBot (http://vztz.org, v0.1)";
  constexpr char YellowTextChannel[] = "/api/channels/934658253902708736/messages";
  constexpr char ItemDiscoveryChannel[] = "/api/channels/934658203189395486/messages";
  constexpr char OOCChannel[] = "/api/channels/933936128313155637/messages";
  constexpr char WorldEmoteChannel[] = "/api/channels/933936128313155637/messages";

  enum class Channel : uint32
  {
      YellowText,
      ItemDiscovery,
      OOC,
      WorldEmote
  };
}
#endif
