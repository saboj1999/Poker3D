#include "../src/Jukebox.h"
#include <cassert>
#include <iostream>
int main() {
    using namespace Poker3D::Jukebox;
    const auto center=bounds.center;
    assert(looksAt(center+glm::vec3{0,0,3},glm::vec3{0,0,-1},center+glm::vec3{0,0,1}));
    assert(!looksAt(center+glm::vec3{0,0,3},glm::vec3{1,0,0},center+glm::vec3{0,0,1}));
    assert(!looksAt(center+glm::vec3{0,0,3},glm::vec3{0,0,-1},center+glm::vec3{0,0,2.3f}));
    auto empty=panel(); assert(empty.text==emptyText && empty.actions.size()==1 && empty.actions.front().id==close);
    const std::array mocked{Poker3D::LocalMusic::Track{"Fixture only",{}}};
    const auto listed=panel(mocked);
    assert(listed.actions.size()==5 && listed.actions.front().enabled);
    Menu menu; Menu::Input in{}; in.confirm=true;
    const auto opened=menu.open(std::move(empty),Menu::Cursor::Captured,in);
    assert(opened && opened->consumeGameplay && opened->cursor==Menu::Cursor::Normal);
    assert(!menu.update(in).activated);
    in.confirm=false; menu.update(in);
    in.back=true; const auto closed=menu.update(in);
    assert(closed.cursor==Menu::Cursor::Captured && closed.consumeGameplay && !menu.panel());
    in.back=false; assert(menu.update(in).consumeGameplay);
    assert(!menu.update(in).consumeGameplay);
    assert(menu.open(panel(),Menu::Cursor::Hidden,in));
    in.pointerDown=true; in.hovered=close; assert(!menu.update(in).activated);
    in.pointerDown=false; assert(menu.update(in).activated==close);
    assert(menu.close(in).cursor==Menu::Cursor::Hidden);
    std::cout<<"PASS: jukebox reach/ray, empty and metadata-only catalog, keyboard back and pointer close, cursor restoration and input fence.\n";
}
