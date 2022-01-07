#include "anticheat.h"
#include "database.h"
#include "../common/global_define.h"
#include "../common/emu_opcodes.h"
#include "../common/rulesys.h"
#include "../common/packet_dump.h"
#include "../common/misc.h"
#include "../common/eq_packet.h"
#include "../common/string_util.h"
#include "../common/shareddb.h"

bool AntiCheat::ChecksumVerificationZoning(uint32 account_id, const char* accountname)
{

	if (admin >= RuleI(GM, MinStatusToBypassCheckSumVerification))
	{
		LogInfo("ChecksumVerificationFinal(): Client Passed with GM Status, Account ID [{}], Account Name [{}]", account_id, accountname);
		return true;
	}

	// Determine if client has sent all checksum packets including anticheat
	if ((OP_World_Client_CRC1_Count == 0) ||
		(OP_World_Client_CRC1_Current == 0))
	{
		LogInfo("ChecksumVerificationZoning(): Client failed to send some or all OP_World_Client_CRC packets, possible hack attempt to bypass verification. Account ID [{}], Account Name [{}]", account_id, accountname);
		LogInfo("ChecksumVerificationZoning(): CRC1 Count [{}], Account ID [{}], Account Name [{}]",
			OP_World_Client_CRC1_Count, account_id, accountname);
		return false;
	}

	// Query Checksum Table
	std::string query = StringFormat("SELECT `id`, `opcode`, `checksum` FROM `checksum` WHERE `id` = 1");
	auto results = m_db->QueryDatabase(query);

	if ((!results.Success()) || (results.RowCount() == 0))
	{
		LogError("ChecksumVerificationZoning(): Failed to query `checksum` table!");
		return false;
	}

	auto row = results.begin();
	int		id = atoi(row[0]);
	uint64	checksum = atoll(row[2]);

	LogInfo("ChecksumVerificationZoning(): Row [{}], OPCode [{}], Checksum [{}], Account ID [{}], Account Name [{}]", id, row[1], checksum, account_id, accountname);

	if (OP_World_Client_CRC1_Current == checksum)
	{
		LogInfo("ChecksumVerificationZoning(): Client Passed [{}] Validation, Expected [{}], Received [{}], Account ID [{}], Account Name [{}]", row[1], checksum, OP_World_Client_CRC1_Current, account_id, accountname);
		return true;
	}

	LogInfo("ChecksumVerificationZoning(): Client Failed [{}] Validation, Expected [{}], Received [{}], Account ID [{}], Account Name [{}]", row[1], checksum, OP_World_Client_CRC1_Current, account_id, accountname);
	return false;
}

bool AntiCheat::ChecksumVerificationFinal(uint32 account_id, const char* accountname, uint32 ip)
{
	LogInfo("ChecksumVerificationFinal(): account_id [{}], accountname [{}], ip [{}]", account_id, accountname, ip);
	LogInfo("ChecksumVerificationFinal(): OP_World_Client_CRC1_Current [{}]", OP_World_Client_CRC1_Current);
	LogInfo("ChecksumVerificationFinal(): OP_World_Client_CRC2_Current [{}]", OP_World_Client_CRC2_Current);
	LogInfo("ChecksumVerificationFinal(): OP_World_Client_CRC3_Current [{}]", OP_World_Client_CRC3_Current);
	LogInfo("ChecksumVerificationFinal(): AntiCheatFileChecksum [{}]", AntiCheatFileChecksum);

	// Determine if client has sent all checksum packets including anticheat
	if ((OP_World_Client_CRC1_Count == 0) ||
		(OP_World_Client_CRC2_Count == 0) ||
		(OP_World_Client_CRC3_Count == 0) ||
		(OP_World_Client_CRC1_Current == 0) ||
		(OP_World_Client_CRC2_Current == 0) ||
		(OP_World_Client_CRC3_Current == 0) ||
		!anticheat_loaded)
	{
		LogInfo("ChecksumVerificationFinal(): Client failed to send some or all OP_World_Client_CRC packets, possible hack attempt to bypass verification. Account ID [{}], Account Name [{}]", account_id, accountname);
		LogInfo("ChecksumVerificationFinal(): CRC1 Count [{}], CRC2 Count [{}], CRC3 Count [{}], AntiCheat Loaded [{}], Account ID [{}], Account Name [{}]",
			OP_World_Client_CRC1_Count, OP_World_Client_CRC2_Count, OP_World_Client_CRC3_Count, anticheat_loaded, account_id, accountname);
		return false;
	}

	// Query Checksum Table
	std::string query = StringFormat("SELECT `id`, `opcode`, `checksum` FROM `checksum`");
	auto results = m_db->QueryDatabase(query);

	if ((!results.Success()) || (results.RowCount() == 0))
	{
		LogError("ChecksumVerificationFinal(): Failed to query `checksum` table!");
		return false;
	}

	int failed = 0;

	// Cycle thru every checksum
	for (auto row = results.begin(); row != results.end(); ++row) {

		int		id = atoi(row[0]);
		uint64	checksum = atoll(row[2]);

		LogInfo("ChecksumVerificationFinal(): Row [{}], OPCode [{}], Checksum [{}], Account ID [{}], Account Name [{}]", id, row[1], checksum, account_id, accountname);

		switch (id)
		{
		case 1: // OP_World_Client_CRC1
			if (OP_World_Client_CRC1_Current == checksum)
			{
				LogInfo("ChecksumVerificationFinal(): Passed [{}] Validation, Expected [{}], Received [{}], Account ID [{}], Account Name [{}]", row[1], checksum, OP_World_Client_CRC1_Current, account_id, accountname);
				continue;
			}
			LogInfo("ChecksumVerificationFinal(): Failed [{}] Validation, Expected [{}], Received [{}], Account ID [{}], Account Name [{}]", row[1], checksum, OP_World_Client_CRC1_Current, account_id, accountname);
			failed++;
			break;
		case 2: // OP_World_Client_CRC2
			if (OP_World_Client_CRC2_Current == checksum)
			{
				LogInfo("ChecksumVerificationFinal(): Passed [{}] Validation, Expected [{}], Received [{}], Account ID [{}], Account Name [{}]", row[1], checksum, OP_World_Client_CRC2_Current, account_id, accountname);
				continue;
			}
			LogInfo("ChecksumVerificationFinal(): Failed [{}] Validation, Expected [{}], Received [{}], Account ID [{}], Account Name [{}]", row[1], checksum, OP_World_Client_CRC2_Current, account_id, accountname);
			failed++;
			break;
		case 3: // OP_World_Client_CRC3
			if (OP_World_Client_CRC3_Current == checksum)
			{
				LogInfo("ChecksumVerificationFinal(): Passed [{}] Validation, Expected [{}], Received [{}], Account ID [{}], Account Name [{}]", row[1], checksum, OP_World_Client_CRC3_Current, account_id, accountname);
				continue;
			}
			LogInfo("ChecksumVerificationFinal(): Failed [{}] Validation, Expected [{}], Received [{}], Account ID [{}], Account Name [{}]", row[1], checksum, OP_World_Client_CRC3_Current, account_id, accountname);
			failed++;
			break;

		case 4: // Anticheat
			if (AntiCheatChecksum == checksum)
			{
				LogInfo("ChecksumVerificationFinal(): Passed [{}] Validation, Expected [{}], Received [{}], Account ID [{}], Account Name [{}]", row[1], checksum, AntiCheatChecksum, account_id, accountname);
				continue;
			}
			LogInfo("ChecksumVerificationFinal(): Failed [{}] Validation, Expected [{}], Received [{}], Account ID [{}], Account Name [{}]", row[1], checksum, AntiCheatChecksum, account_id, accountname);
			failed++;
			break;

		case 5: // AnticheatFile
			if (AntiCheatFileChecksum == checksum)
			{
				LogInfo("ChecksumVerificationFinal(): Passed [{}] Validation, Expected [{}], Received [{}], Account ID [{}], Account Name [{}]", row[1], checksum, AntiCheatFileChecksum, account_id, accountname);
				continue;
			}
			LogInfo("ChecksumVerificationFinal(): Failed [{}] Validation, Expected [{}], Received [{}], Account ID [{}], Account Name [{}]", row[1], checksum, AntiCheatFileChecksum, account_id, accountname);
			failed++;
			break;
		}
	}

	// Update Account Checksum Values
	UpdateAccountChecksum(account_id, ip);

	if (admin >= RuleI(GM, MinStatusToBypassCheckSumVerification))
	{
		LogInfo("ChecksumVerificationFinal(): Client Passed with GM Status and [{}] File Validations, Account ID [{}], Account Name [{}]", failed, account_id, accountname);
		return true;
	}

	// Client failed 1 or more checksum validations
	if (failed > 0) {
		LogInfo("ChecksumVerificationFinal(): Client Failed [{}] File Validations. Account ID [{}], Account Name [{}]", failed, account_id, accountname);
		return false;
	}

	LogInfo("ChecksumVerificationFinal(): Client Passed File Validations. Account ID [{}], Account Name [{}]", failed, account_id, accountname);
	return true;
}

bool AntiCheat::ProcessChecksumPacket(uint32 account_id, const char* accountname, const EQApplicationPacket* app)
{
	Checksum_Struct* cs = (Checksum_Struct*)app->pBuffer;
	EmuOpcode opcode = app->GetOpcode();
	uint64 checksum = cs->checksum;
	uint32 size = app->Size();
	std::string dump = DumpPacketToString(app).c_str();
	bool result = false;

	//if (size != sizeof(Checksum_Struct))
	/*if (size != 2318)
	{
		LogInfo("ProcessChecksumPacket(): Unexpected [{}] Packet Size, Size [{}], Account ID [{}], Account Name [{}]",
			OpcodeNames[opcode], size, account_id, accountname);
		return false;
	}*/

	// Client sends checksum in order, OP_World_Client_CRC1, OP_World_Client_CRC2, OP_World_Client_CRC3
	switch (opcode)
	{
	case OP_World_Client_CRC1: // eqgame.exe
		if (checksum == AntiCheatChecksum)
		{
			LogInfo("ProcessChecksumPacket(): Calling  ProcessAntiCheatPacket()");
			return ProcessAntiCheatPacket(account_id, accountname, app);
		}
		else {
			OP_World_Client_CRC1_Current = checksum;
			OP_World_Client_CRC1_Count++;
			LogInfo("ProcessChecksumPacket(): Setting OP_World_Client_CRC1 [{}], Count [{}]", OP_World_Client_CRC1_Current, OP_World_Client_CRC1_Count);
		}
		result = true;
		break;
	case OP_World_Client_CRC2: // SkillCaps.txt
		OP_World_Client_CRC2_Current = checksum;
		OP_World_Client_CRC2_Count++;
		LogInfo("ProcessChecksumPacket(): Setting OP_World_Client_CRC2 [{}], Count [{}]", OP_World_Client_CRC2_Current, OP_World_Client_CRC2_Count);
		result = true;
		break;
	case OP_World_Client_CRC3: // BaseData.txt
		OP_World_Client_CRC3_Current = checksum;
		OP_World_Client_CRC3_Count++;
		LogInfo("ProcessChecksumPacket(): Setting OP_World_Client_CRC3 [{}], Count [{}]", OP_World_Client_CRC3_Current, OP_World_Client_CRC3_Count);
		result = true;
		break;
	}

	LogInfo("ProcessChecksumPacket(): OPCode [{}], Checksum [{}], Size [{}], Account ID [{}], Account Name [{}]", OpcodeNames[opcode], checksum, size, account_id, accountname);
	return result;
}

bool AntiCheat::ProcessAntiCheatPacket(uint32 account_id, const char* accountname, const EQApplicationPacket* app)
{
	anticheat_checksum_packet* cs = (anticheat_checksum_packet*)app->pBuffer;
	EmuOpcode opcode = app->GetOpcode();
	uint32 size = app->Size();

	uint64 checksum = cs->checksum;
	uint32 file_checksum = cs->dwFilesChecksum;

	for (int i = 0; i < 16; i++)
	{
		if (cs->mac_address[i].Type >= 1)
		{
			simple_decrypt((unsigned char*)cs->mac_address[i].Description, sizeof(cs->mac_address[i].Description));
			UpdateAccountMAC(account_id, cs->mac_address[i].Type, cs->mac_address[i].Address, cs->mac_address[i].Description);
		}
	}

	AntiCheatFileChecksum = file_checksum;
	anticheat_loaded = true;

	LogInfo("ProcessAntiCheatPacket(): OPCode [{}], Checksum [{}], File Checksum [{}]", OpcodeNames[opcode], checksum, file_checksum);
	return true;
}

void AntiCheat::ChecksumDump(uint32 accountid, const char* accountname, const EQApplicationPacket* app)
{
	if (!RuleB(World, ChecksumDump))
		return;

	Checksum_Struct* cs = (Checksum_Struct*)app->pBuffer;
	EmuOpcode opcode = app->GetOpcode();
	uint64 checksum = cs->checksum;
	uint32 size = app->Size();
	std::string dump = DumpPacketToString(app).c_str();

	std::string query = StringFormat("INSERT INTO `checksum_dump`(`acct_id`, `acct_name`, `opcode`, `checksum`, `dump`) VALUES ('%i', '%s', '%s', '%lld', '%s')",
		accountid, accountname, OpcodeNames[opcode], checksum, EscapeString(dump).c_str());

	m_db->QueryDatabase(query);
}

void AntiCheat::UpdateAccountChecksum(uint32 accountid, uint32 ip)
{
	std::string query = fmt::format ( SQL (INSERT INTO account_login (account_id, ip, OP_World_Client_CRC1, OP_World_Client_CRC2, OP_World_Client_CRC3, AntiCheatChecksum, AntiCheatFileChecksum) VALUES('{}', '{}', '{}', '{}', '{}', '{}', '{}')),
		accountid,
		long2ip(ip).c_str(),
		OP_World_Client_CRC1_Current,
		OP_World_Client_CRC2_Current,
		OP_World_Client_CRC3_Current,
		AntiCheatChecksum,
		AntiCheatFileChecksum);

	m_db->QueryDatabase(query);
}

void AntiCheat::UpdateAccountMAC(uint32 accountid, uint32 type, uint64 address, const char* description)
{
	std::string query = fmt::format ( SQL (INSERT INTO account_mac 
										(account_id,
										type,
										address,
										description)
										VALUES('{}', '{}', '{}', '{}') ON DUPLICATE KEY UPDATE count=count+1),
										accountid,
										type,
										address,
										description);

	m_db->QueryDatabase(query);
}

void AntiCheat::UpdateAuthorizedChecksums(uint32 accountid)
{
	m_db->QueryDatabase(fmt::format("UPDATE `checksum` SET `checksum` = (SELECT `OP_World_Client_CRC1` FROM `account_login` WHERE `id` = (SELECT MAX(ID) FROM `account_login` WHERE `account_id` = {})) WHERE `opcode` = 'OP_World_Client_CRC1'", accountid));
	m_db->QueryDatabase(fmt::format("UPDATE `checksum` SET `checksum` = (SELECT `OP_World_Client_CRC2` FROM `account_login` WHERE `id` = (SELECT MAX(ID) FROM `account_login` WHERE `account_id` = {})) WHERE `opcode` = 'OP_World_Client_CRC2'", accountid));
	m_db->QueryDatabase(fmt::format("UPDATE `checksum` SET `checksum` = (SELECT `OP_World_Client_CRC3` FROM `account_login` WHERE `id` = (SELECT MAX(ID) FROM `account_login` WHERE `account_id` = {})) WHERE `opcode` = 'OP_World_Client_CRC3'", accountid));
	m_db->QueryDatabase(fmt::format("UPDATE `checksum` SET `checksum` = (SELECT `AntiCheatChecksum` FROM `account_login` WHERE `id` = (SELECT MAX(ID) FROM `account_login` WHERE `account_id` = {})) WHERE `opcode` = 'AntiCheatChecksum'", accountid));
	m_db->QueryDatabase(fmt::format("UPDATE `checksum` SET `checksum` = (SELECT `AntiCheatFileChecksum` FROM `account_login` WHERE `id` = (SELECT MAX(ID) FROM `account_login` WHERE `account_id` = {})) WHERE `opcode` = 'AntiCheatFileChecksum'", accountid));
}
