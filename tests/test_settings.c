#include "gameplay/session.h"
#include "world/levels.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"settings failure line %d: %s\n",__LINE__,#x); return 1; } } while(0)
#define KEY(k) SESSION_KEY(SESSION_##k)
static void press(game_session *s, uint16_t k) { session_tick(s,k); session_tick(s,0); }
static int codec_tests(void) {
    game_settings s,t; uint8_t bytes[SETTINGS_BYTES];
    settings_defaults(&s); CHECK(s.difficulty==DIFFICULTY_NORMAL && s.controls==CONTROLS_ARROWS);
    s.difficulty=DIFFICULTY_HARD; s.controls=CONTROLS_NUMBERS;
    CHECK(settings_encode(&s,bytes)); settings_defaults(&t); CHECK(settings_decode(&t,bytes,sizeof(bytes)));
    CHECK(t.difficulty==s.difficulty && t.controls==s.controls);
    bytes[6]=1; bytes[7]^=1; CHECK(settings_decode(&t,bytes,sizeof(bytes)));
    CHECK(t.difficulty==s.difficulty && t.controls==s.controls);
    CHECK(settings_encode(&t,bytes) && bytes[6]==0);
    bytes[4]^=1; CHECK(!settings_decode(&t,bytes,sizeof(bytes)) && t.difficulty==DIFFICULTY_HARD);
    CHECK(!settings_decode(&t,bytes,sizeof(bytes)-1)); s.controls=99; CHECK(!settings_encode(&s,bytes));
    CHECK(settings_translate_keys(PHYS_8|PHYS_FIRE,CONTROLS_NUMBERS,0)==(KEY(UP)|KEY(FIRE)));
    CHECK(settings_translate_keys(PHYS_YEQU,CONTROLS_ARROWS,0)==KEY(STRAFE_LEFT));
    CHECK(settings_translate_keys(PHYS_WINDOW,CONTROLS_ARROWS,0)==KEY(STRAFE_RIGHT));
    CHECK(settings_translate_keys(PHYS_7,CONTROLS_NUMBERS,0)==KEY(STRAFE_LEFT));
    CHECK(settings_translate_keys(PHYS_9,CONTROLS_NUMBERS,0)==KEY(STRAFE_RIGHT));
    CHECK(!(settings_translate_keys(PHYS_UP,CONTROLS_NUMBERS,0)&KEY(UP)));
    CHECK(settings_translate_keys(PHYS_UP,CONTROLS_NUMBERS,1)&KEY(UP));
    return 0;
}
static int session_tests(void) {
    game_session s; unsigned i;
    session_init(&s); press(&s,KEY(DOWN)); press(&s,KEY(SELECT)); CHECK(s.game.menu==MENU_OPTIONS);
    press(&s,KEY(SELECT)); CHECK(s.settings.difficulty==DIFFICULTY_HARD && s.settings_dirty);
    press(&s,KEY(DOWN)); press(&s,KEY(SELECT)); CHECK(s.settings.controls==CONTROLS_NUMBERS);
    press(&s,KEY(DOWN)); press(&s,KEY(SELECT)); CHECK(s.game.menu==MENU_TITLE);
    press(&s,KEY(SELECT)); CHECK(s.game.menu==MENU_NONE && s.active_difficulty==DIFFICULTY_HARD);
    CHECK(s.game.player.health==80 && s.game.player.ammo[0]==35 && s.game.enemies[0].health==125 && s.game.enemies[0].move_speed==20);
    {
        int32_t x=s.player.position.x;
        for (i=0;i<2;i++) session_tick(&s,settings_translate_keys(PHYS_8,s.settings.controls,0));
        CHECK(s.player.position.x>x+COLLISION_UNITS_PER_TILE/8);
        session_tick(&s,0);
    }
    {
        int32_t y=s.player.position.y;
        session_tick(&s,settings_translate_keys(PHYS_9,s.settings.controls,0));
        CHECK(s.player.position.y>y);
        session_tick(&s,0);
    }
    press(&s,KEY(BACK)); press(&s,KEY(DOWN)); press(&s,KEY(SELECT)); CHECK(s.game.menu==MENU_OPTIONS);
    press(&s,KEY(RIGHT)); CHECK(s.settings.difficulty==DIFFICULTY_EASY && s.active_difficulty==DIFFICULTY_HARD);
    press(&s,KEY(BACK)); CHECK(s.game.menu==MENU_PAUSE);
    /* Hold down: one initial move, then deterministic delay and repeats. */
    session_tick(&s,KEY(DOWN)); CHECK(s.game.menu_cursor==1);
    for(i=0;i<19;i++) session_tick(&s,KEY(DOWN));
    CHECK(s.game.menu_cursor==1); session_tick(&s,KEY(DOWN)); CHECK(s.game.menu_cursor==2);
    session_tick(&s,0);
    return 0;
}
static int profile_tests(void) {
    unsigned d;
    for (d=0; d<DIFFICULTY_COUNT; ++d) {
        game_session s;
        const difficulty_profile *p=settings_profile((uint8_t)d);
        session_init(&s); s.settings.difficulty=(uint8_t)d; press(&s,KEY(SELECT));
        CHECK(s.game.player.health==p->health && s.game.player.ammo[0]==p->ammo);
        CHECK(s.game.enemies[0].health==(100*p->enemy_health_percent+50)/100);
        CHECK(s.game.enemies[0].move_speed==p->enemy_speed);
        s.game.enemies[0].x=(s.player.position.x/256)+OBJECTS_FIXED_ONE;
        s.game.enemies[0].y=s.player.position.y/256;
        s.game.enemies[0].state=ENEMY_STATE_CHASING; s.game.enemies[0].attack_cooldown=0;
        session_tick(&s,0);
        CHECK(s.game.player.health==p->health-p->enemy_damage);
        s.player.position.x=10*COLLISION_UNITS_PER_TILE+COLLISION_UNITS_PER_TILE/2;
        s.player.position.y=5*COLLISION_UNITS_PER_TILE+COLLISION_UNITS_PER_TILE/2;
        s.game.enemy_count=0;
        session_tick(&s,0);
        CHECK(s.game.player.health==(p->health-p->enemy_damage+(25*p->pickup_percent+50)/100 > p->health ? p->health : p->health-p->enemy_damage+(25*p->pickup_percent+50)/100));
        CHECK((s.pickups_taken & (1u<<1))!=0);
    }
    return 0;
}
int main(void) { CHECK(!codec_tests()); CHECK(!session_tests()); CHECK(!profile_tests()); puts("settings tests passed"); return 0; }
