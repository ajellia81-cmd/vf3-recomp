#include "../../src/host/menu_languages.h"
#include <cassert>
using namespace vf3_menu_text;
int main()
{
 static_assert(language_count==13);
 static_assert(std::size(shared)==139);
 assert(localized("Smooth motion",korean)=="스무드 모션");
 assert(localized("Resolution",korean)=="해상도");
 assert(localized("PAUSED",6)!="PAUSED");
 assert(localized("PAUSED",9)!="PAUSED");
 assert(localized("PAUSED",11)!="PAUSED");
 assert(localized("PAUSED",12)!="PAUSED");
 assert(localized("2868 x 1320 (iPhone)",6)=="2868 x 1320 (iPhone)");
 assert(localized("PAUSED",13)=="PAUSED");
}
