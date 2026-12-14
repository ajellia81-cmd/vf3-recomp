#include "menu_ko.h"
#include <cassert>
int main() {
    using vf3_menu_text::translate;
    assert(translate("Show FPS", false)=="Show FPS");
    assert(translate("Show FPS", true)=="FPS 표시");
    assert(translate("Shows the frame rate (inside the safe area on iOS).", true)=="iOS 화면의 안전 영역에 초당 프레임 수를 표시합니다.");
    assert(translate("Resolution",true)=="해상도");
    assert(translate("Vibration",true)=="진동");
    assert(translate("Pad buttons",true)=="버튼 설정");
    assert(translate("Resume",true)=="게임으로 돌아가기");
    assert(translate("Smooth motion",true)=="스무드 모션");
    assert(translate("Press a pad button for Guard (player 2). View or Esc keeps it; Delete clears it.",true)=="패드 버튼을 누르세요: 가드 (2P). View 또는 Esc로 유지하고 Delete로 해제합니다.");
    assert(translate("Any pad: Backbone One Pro",true)=="아무 패드: Backbone One Pro");
}
