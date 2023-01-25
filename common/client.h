#include "eq_packet_structs.h"
#include "classes.h"
#include "races.h"
#include "skills.h"
#include "languages.h"
#include "rulesys.h"
#include "shareddb.h"

uint32 SetStartingSkills(SharedDatabase* db, PlayerProfile_Struct* pp, uint8 client_version);
uint32 SetStartingLanguages(PlayerProfile_Struct* pp);


uint32 GetRaceStartingSkills(uint32 skill, uint32 race);
uint32 GetRacialLanguages(uint8 language, uint32 race);
uint32 GetClassLanguages(uint8 language, uint32 class_);
