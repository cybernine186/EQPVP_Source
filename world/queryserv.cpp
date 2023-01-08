#include "../common/global_define.h"
#include "../common/eqemu_logsys.h"
#include "queryserv.h"
#include "world_config.h"
#include "clientlist.h"
#include "zonelist.h"
#include "../common/discordbot_config.h"

#include "../common/md5.h"
#include "../common/packet_dump.h"

extern ClientList client_list;
extern ZSList zoneserver_list;

QueryServConnection::QueryServConnection()
{
}

void QueryServConnection::AddConnection(std::shared_ptr<EQ::Net::ServertalkServerConnection> connection)
{
	//Set handlers
	connection->OnMessage(ServerOP_QueryServGeneric, std::bind(&QueryServConnection::HandleGenericMessage, this, std::placeholders::_1, std::placeholders::_2));
	connection->OnMessage(ServerOP_LFGuildUpdate, std::bind(&QueryServConnection::HandleLFGuildUpdateMessage, this, std::placeholders::_1, std::placeholders::_2));
	m_streams.insert(std::make_pair(connection->GetUUID(), connection));
}

void QueryServConnection::RemoveConnection(std::shared_ptr<EQ::Net::ServertalkServerConnection> connection)
{
	auto iter = m_streams.find(connection->GetUUID());
	if (iter != m_streams.end()) {
		m_streams.erase(iter);
	}
}

void QueryServConnection::HandleGenericMessage(uint16_t opcode, EQ::Net::Packet &p) {
	uint32 ZoneID = p.GetUInt32(0);
	uint16 InstanceID = p.GetUInt32(4);
	ServerPacket pack(opcode, p);
	zoneserver_list.SendPacket(ZoneID, InstanceID, &pack);
}

void QueryServConnection::HandleLFGuildUpdateMessage(uint16_t opcode, EQ::Net::Packet &p) {
	ServerPacket pack(opcode, p);
	zoneserver_list.SendPacket(&pack);
}

bool QueryServConnection::SendPacket(ServerPacket* pack)
{
	for (auto &stream : m_streams) {
		stream.second->SendPacket(pack);
	}

	return true;
}

void QueryServConnection::SendDiscordMessage(DiscordBot::Channel Channel, const std::string& Message)
{
	auto pack = new ServerPacket(ServerOP_QSSendDiscordMessage, Message.length() + 10);
	pack->WriteUInt32((uint32)Channel);
	pack->WriteUInt32(Message.length());
	pack->WriteString(Message.c_str());

	for (auto& stream : m_streams) {
		stream.second->SendPacket(pack);
	}

	safe_delete(pack);
}

void QueryServConnection::ReportHack(std::string account, std::string character, std::string zone, std::string hacked)
{
	auto outapp = new ServerPacket(ServerOP_QSReportHacker, sizeof(AntiCheatReportCheaters_Struct));
	AntiCheatReportCheaters_Struct* discord = (AntiCheatReportCheaters_Struct*)outapp->pBuffer;
	strcpy(discord->AccountName, account.c_str());
	strcpy(discord->CharacterName, character.c_str());
	strcpy(discord->Zone, zone.c_str());
	strcpy(discord->Hacked, hacked.c_str());

	for (auto& stream : m_streams) {
		stream.second->SendPacket(outapp);
	}
	safe_delete(outapp);
}
