#pragma once
#include "types.h"
#include "../common/eq_packet_structs.h"

class AntiCheat;
class EQApplicationPacket;
class Database;

#pragma pack(1)

struct cheat_packet {
	short bIsCheating;
	char info[1024];
};

struct mac_address {
	uint32 Type;
	uint64 Address;
	char Description[132];
};

struct anticheat_checksum_packet {
	uint64 checksum;
	uint32 dwFilesChecksum;
	struct mac_address mac_address[16];
};

struct Checksum_Struct {
	uint64 checksum;
	uint32 test1;
	uint32 test2;
	//uint8  data[2048];
};

#pragma pack()

static inline void simple_decrypt(unsigned char* s, unsigned int size)
{
	for (unsigned int m = 0; m < size; ++m)
	{
		unsigned char c = s[m];
		c ^= 0x9e;
		c = ~c;
		c -= m;
		c ^= 0x14;
		c += m;
		c ^= 0xe3;
		c += m;
		c ^= 0x50;
		c += m;
		c = ~c;
		c += 0x17;
		c = ~c;
		c -= m;
		c = ~c;
		c ^= m;
		s[m] = c;
	}
}

class AntiCheat {

public:
	void		SetDatabase(Database *db) { m_db = db; };
	bool		ChecksumVerificationFinal(uint32 account_id, const char* accountname, uint32 ip = 0);
	bool		ChecksumVerificationZoning(uint32 account_id, const char* accountname);
	bool		ProcessChecksumPacket(uint32 account_id, const char* accountname, const EQApplicationPacket* app);
	bool		ProcessAntiCheatPacket(uint32 account_id, const char* accountname, const EQApplicationPacket* app);
	void		ChecksumDump(uint32 accountid, const char* accountname, const EQApplicationPacket* app);
	void		UpdateAccountChecksum(uint32 accountid, uint32 ip);
	void		UpdateAccountMAC(uint32 accountid, uint32 type, uint64 address, const char* description);
	void		UpdateAuthorizedChecksums(uint32 accountid);

private:

	int16		admin = 0;
	uint64		AntiCheatChecksum = 7093768032982758;		// AntiCheat Checksum
	uint32		AntiCheatFileChecksum = 0;						// AntiCheat File Checksum
	bool		anticheat_loaded = false;
	int8		OP_World_Client_CRC1_Count = 0;
	int8		OP_World_Client_CRC2_Count = 0;
	int8		OP_World_Client_CRC3_Count = 0;
	uint64		OP_World_Client_CRC1_Current = 0;		// eqgame.exe
	uint64		OP_World_Client_CRC2_Current = 0;		// SkillCaps.txt
	uint64		OP_World_Client_CRC3_Current = 0;		// BaseData.txt

protected:
	Database	*m_db;
};
