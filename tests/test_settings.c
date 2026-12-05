#include "gameplay/session.h"
#include "audio/audio.h"
#include "world/levels.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"settings failure line %d: %s\n",__LINE__,#x); return 1; } } while(0)
#define KEY(k) SESSION_KEY(SESSION_##k)
typedef struct { int initialized, played, stopped, shutdown, fail; } fake_audio;
static int init(void *p) { fake_audio *f=p; ++f->initialized; return !f->fail; }
static int play(void *p, const uint8_t *samples, uint16_t count, uint16_t rate) { fake_audio *f=p; if (!samples || !count || rate != 8192) return 0; ++f->played; return !f->fail; }
static void stop(void *p) { ++((fake_audio *)p)->stopped; }
static void shutdown_backend(void *p) { ++((fake_audio *)p)->shutdown; }
static void press(game_session *s, uint8_t k) { session_tick(s,k); session_tick(s,0); }
static int sound_tests(void) {
    fake_audio fake={0}; audio_state a; audio_backend backend={init,play,stop,shutdown_backend,&fake};
    audio_init(&a,0,1); CHECK(!a.available && !audio_play(&a,SOUND_FIRE)); audio_shutdown(&a);
    fake.fail=1; audio_init(&a,&backend,1); CHECK(!a.available && !audio_play(&a,SOUND_FIRE)); audio_shutdown(&a); CHECK(!fake.shutdown);
    fake.fail=0; audio_init(&a,&backend,1); CHECK(a.available && audio_play(&a,SOUND_FIRE) && fake.played==1);
    CHECK(!audio_play(&a,(sound_id)SOUND_COUNT)); audio_set_enabled(&a,0); CHECK(!audio_play(&a,SOUND_MENU) && fake.stopped==1);
    audio_set_enabled(&a,1); fake.fail=1; CHECK(!audio_play(&a,SOUND_HURT) && !a.available && fake.stopped==2); audio_shutdown(&a); CHECK(fake.shutdown==1);
    {
        game_session s; int before;
        fake.fail=0; session_init(&s); audio_init(&s.audio,&backend,1);
        press(&s,KEY(DOWN)); CHECK(fake.played==3);
        press(&s,KEY(UP)); press(&s,KEY(SELECT)); before=fake.played;
        press(&s,KEY(FIRE)); CHECK(fake.played>before);
        s.game.player.health=50;
        s.player.position.x=10*COLLISION_UNITS_PER_TILE+COLLISION_UNITS_PER_TILE/2;
        s.player.position.y=5*COLLISION_UNITS_PER_TILE+COLLISION_UNITS_PER_TILE/2;
        before=fake.played; session_tick(&s,0); CHECK(fake.played>before);
        audio_set_enabled(&s.audio,0); before=fake.played;
        s.game.player.weapon_cooldown=0; press(&s,KEY(FIRE)); CHECK(fake.played==before);
        audio_shutdown(&s.audio);
    }
    return 0;
}
static int codec_tests(void) {
    game_settings s,t; uint8_t bytes[SETTINGS_BYTES];
    settings_defaults(&s); CHECK(s.difficulty==DIFFICULTY_NORMAL && s.controls==CONTROLS_ARROWS);
    s.difficulty=DIFFICULTY_HARD; s.controls=CONTROLS_NUMBERS; s.sound_enabled=0;
    CHECK(settings_encode(&s,bytes)); settings_defaults(&t); CHECK(settings_decode(&t,bytes,sizeof(bytes)));
    CHECK(t.difficulty==s.difficulty && t.controls==s.controls && t.sound_enabled==s.sound_enabled);
    bytes[4]^=1; CHECK(!settings_decode(&t,bytes,sizeof(bytes)) && t.difficulty==DIFFICULTY_HARD);
    CHECK(!settings_decode(&t,bytes,sizeof(bytes)-1)); s.controls=99; CHECK(!settings_encode(&s,bytes));
    CHECK(settings_translate_keys(PHYS_8|PHYS_FIRE,CONTROLS_NUMBERS,0)==(KEY(UP)|KEY(FIRE)));
    CHECK(!(settings_translate_keys(PHYS_UP,CONTROLS_NUMBERS,0)&KEY(UP)));
    CHECK(settings_translate_keys(PHYS_UP,CONTROLS_NUMBERS,1)&KEY(UP));
    return 0;
}
static int session_tests(void) {
    game_session s; unsigned i;
    session_init(&s); press(&s,KEY(DOWN)); press(&s,KEY(SELECT)); CHECK(s.game.menu==MENU_OPTIONS);
    press(&s,KEY(SELECT)); CHECK(s.settings.difficulty==DIFFICULTY_HARD && s.settings_dirty);
    press(&s,KEY(DOWN)); press(&s,KEY(SELECT)); CHECK(s.settings.controls==CONTROLS_NUMBERS);
    press(&s,KEY(DOWN)); press(&s,KEY(SELECT)); CHECK(!s.settings.sound_enabled);
    press(&s,KEY(BACK)); CHECK(s.game.menu==MENU_TITLE);
    press(&s,KEY(SELECT)); CHECK(s.game.menu==MENU_NONE && s.active_difficulty==DIFFICULTY_HARD);
    CHECK(s.game.player.health==80 && s.game.player.ammo[0]==35 && s.game.enemies[0].health==125 && s.game.enemies[0].move_speed==20);
    {
        int32_t x=s.player.position.x;
        for (i=0;i<2;i++) session_tick(&s,settings_translate_keys(PHYS_8,s.settings.controls,0));
        CHECK(s.player.position.x>x+COLLISION_UNITS_PER_TILE/8);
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
int main(void) { CHECK(!sound_tests()); CHECK(!codec_tests()); CHECK(!session_tests()); CHECK(!profile_tests()); puts("settings and audio tests passed"); return 0; }
