#pragma once

#include <types.h>

namespace cf { class CfObjectActor; }

// Questions the voice threads ask about the party. name-guess
int getVoiceMemberId(cf::CfObjectActor* handle);
bool isVoiceMemberId(int memberId);
int collectLivingMembers(cf::CfObjectActor** out, int capacity, cf::CfObjectActor* exclude);
int countLivingMembers(cf::CfObjectActor* exclude);
bool isEarlyReynAndRiki(cf::CfObjectActor* a, cf::CfObjectActor* b);
bool isEarlyShulkAndFiora(cf::CfObjectActor* a, cf::CfObjectActor* b);
int isEarlyFiora(cf::CfObjectActor* handle);
int isEarlyMeliaAndShulk(cf::CfObjectActor* a, cf::CfObjectActor* b);
int isAloneShulkFioraOrMelia(cf::CfObjectActor* handle);
bool isBeforeStory94();
cf::CfObjectActor* findLivingMember(int memberId);
cf::CfObjectActor* pickLivingMember(cf::CfObjectActor* exclude);
