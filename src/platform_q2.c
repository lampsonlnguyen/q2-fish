/* MIPS startup and syscall trampoline from Buddy by Diamond Bond.
 * See ../LICENSE.txt.
 */
#include "fish.h"
#include "clock.h"

long sc(long n, long a, long b, long c, long d, long e, long f);
__asm__(".text\n.set noreorder\n.globl sc\nsc:\n"
        "move $2, $4\nmove $4, $5\nmove $5, $6\nmove $6, $7\n"
        "lw $7, 16($29)\nlw $8, 20($29)\nlw $9, 24($29)\n"
        "addiu $29, $29, -32\nsw $8, 16($29)\nsw $9, 20($29)\n"
        "syscall\naddiu $29, $29, 32\n"
        "beqz $7, 1f\nnop\nsubu $2, $0, $2\n1: jr $31\nnop\n"
        ".globl __start\n__start:\n"
        "lw $4, 0($29)\naddiu $5, $29, 4\nli $8, -8\nand $29, $29, $8\naddiu $29, $29, -32\n"
        "jal q2_main\nnop\nmove $4, $2\nli $2, 4246\nsyscall\n1: b 1b\nnop\n.set reorder\n");

#define SYS_read 4003
#define SYS_write 4004
#define SYS_open 4005
#define SYS_close 4006
#define SYS_unlink 4010
#define SYS_rename 4038
#define SYS_ioctl 4054
#define SYS_mmap 4090
#define SYS_munmap 4091
#define SYS_fsync 4118
#define SYS_bind 4169
#define SYS_recv 4175
#define SYS_socket 4183
#define SYS_poll 4188
#define SYS_clock_gettime 4263
#define SYS_exit_group 4246
#define SYS_fork 4002
#define SYS_execve 4011
#define SYS_kill 4037
#define SYS_wait4 4114
#define SYS_send 4178
#define SYS_socketpair 4184

#define FBIOGET_VSCREENINFO 0x4600
#define FBIOGET_FSCREENINFO 0x4602
#define FBIOPAN_DISPLAY 0x4606
#define O_WRONLY 1
#define O_RDWR 2
#define O_CREAT 0x100
#define O_TRUNC 0x200
#define O_CLOEXEC 0x80000
#define MSG_DONTWAIT 0x40


#define INPUT_SOCKET "/tmp/q2-fish.input.sock"
#define Q2_APP_ID "fish"
#include "q2_app_dir_fs.h"
#define SAVE_FILE q2_app_path("state")
#define SAVE_TEMP q2_app_path("state.new")
static struct fish g;
#define SAVE_MAGIC_V1 0x46495331u
#define SAVE_MAGIC_V2 0x46495332u
#define SAVE_MAGIC_V3 0x46495333u
#define SAVE_MAGIC_V4 0x46495334u
#define SAVE_MAGIC_V5 0x46495335u
#define SAVE_MAGIC_V6 0x46495336u
#define SAVE_MAGIC_V7 0x46495337u /* same layout as v6, new meaning of slot 118 */
#define SAVE_MAGIC_V8 0x46495338u /* v7 plus daily challenges */
#define V5_SPECIES 128
#define OLD_SPECIES 64
struct saved_v1 { u32 magic, coins, caught, record; };
struct saved_v2 {
    u32 magic, coins, total;
    unsigned char wheel_speed, hints, pad[2];
    struct record rec[OLD_SPECIES];
    u32 check;
};
struct saved_v3 {
    u32 magic, coins, total;
    unsigned char wheel_speed, hints, pad[2];
    unsigned char gear[8];
    struct record rec[OLD_SPECIES];
    u32 check;
};
struct saved_v4 {
    u32 magic, coins, total;
    unsigned char wheel_speed, hints, scene, lure_eq;
    unsigned char gear[8];
    unsigned short rod_dur, ball_left;
    unsigned char ball_on, pad[3];
    unsigned char lures[16], balls[8];
    struct record rec[OLD_SPECIES];
    u32 check;
};
struct saved_v5 {
    u32 magic, coins, total;
    unsigned char wheel_speed, hints, scene, lure_eq;
    unsigned char gear[8];
    unsigned short rod_dur, ball_left;
    unsigned char ball_on, pad[3];
    unsigned char lures[16], balls[8];
    struct record rec[V5_SPECIES];
    u32 check;
};
struct saved_v6 {
    u32 magic, coins, total;
    unsigned char wheel_speed, hints, scene, lure_eq;
    unsigned char gear[8];
    unsigned short rod_dur, ball_left;
    unsigned char ball_on, pad[3];
    unsigned char lures[16], balls[8];
    struct record rec[MAX_SPECIES];
    u32 check;
};
struct saved_v8 {
    struct saved_v6 base;              /* v7 layout; base.check covers it as before */
    int daily_day;
    unsigned char bonus_done, pad[3];
    struct daily daily[DAILY_COUNT];
    u32 caught_today[MAX_SPECIES / 32];
    u32 check;
};
_Static_assert(sizeof(struct saved_v5) == 572, "v5 save layout changed");
_Static_assert(sizeof(struct saved_v6) == 1084, "v6 save layout changed");
static union { struct saved_v1 v1; struct saved_v2 v2; struct saved_v3 v3; struct saved_v4 v4; struct saved_v5 v5; struct saved_v6 v6; struct saved_v8 v8; } io;
void *memset(void *dest, int value, __SIZE_TYPE__ n) { unsigned char *p=dest; while(n--) *p++=(unsigned char)value; return dest; }
void *memcpy(void *dest, const void *src, __SIZE_TYPE__ n) { unsigned char *p=dest; const unsigned char *s=src; while(n--) *p++=*s++; return dest; }
static u32 fnv(const void *v, unsigned n) {
    const unsigned char *p=v; u32 h=2166136261u;
    for(unsigned i=0;i<n;i++) { h^=p[i]; h*=16777619u; }
    return h;
}
static void load(void) {
    int fd=(int)sc(SYS_open,(long)SAVE_FILE,O_CLOEXEC,0,0,0,0);
    if(fd<0) return;
    long n=sc(SYS_read,fd,(long)&io,sizeof io,0,0,0);
    sc(SYS_close,fd,0,0,0,0,0);
    int daily=0;
    if(n==(long)sizeof io.v8 && io.v8.base.magic==SAVE_MAGIC_V8 && io.v8.check==fnv(&io.v8,sizeof io.v8-4)
       && io.v8.base.check==fnv(&io.v8.base,sizeof io.v8.base-4)) {
        daily=1; n=(long)sizeof io.v6;   /* the rest reads as v7 */
        io.v6.magic=SAVE_MAGIC_V7;
    }
    if(n==(long)sizeof io.v6 && (io.v6.magic==SAVE_MAGIC_V6 || io.v6.magic==SAVE_MAGIC_V7) && io.v6.check==fnv(&io.v6,sizeof io.v6-4)) {
        g.coins=io.v6.coins; g.total=io.v6.total;
        g.wheel_speed=io.v6.wheel_speed<3?io.v6.wheel_speed:1; g.hints=io.v6.hints!=0;
        g.scene=io.v6.scene<SCENE_COUNT?io.v6.scene:0;
        for(int i=0;i<GEAR_LINES;i++) g.gear[i]=io.v6.gear[i]<GEAR_TIERS?io.v6.gear[i]:0;
        g.rod_dur=io.v6.rod_dur<=fish_rod_max(&g)?io.v6.rod_dur:fish_rod_max(&g);
        for(int i=0;i<LURE_KINDS;i++) g.lures[i]=io.v6.lures[i]<=ITEM_MAX?io.v6.lures[i]:ITEM_MAX;
        for(int i=0;i<BALL_KINDS;i++) g.balls[i]=io.v6.balls[i]<=ITEM_MAX?io.v6.balls[i]:ITEM_MAX;
        g.lure_eq=io.v6.lure_eq<=LURE_KINDS&&(io.v6.lure_eq==0||g.lures[io.v6.lure_eq-1])?io.v6.lure_eq:0;
        g.ball_on=io.v6.ball_on<=BALL_KINDS?io.v6.ball_on:0;
        g.ball_left=g.ball_on?io.v6.ball_left:0;
        for(int i=0;i<MAX_SPECIES;i++) g.rec[i]=io.v6.rec[i];
        /* hooks live in the spare lure slots 9..12, the one on the line in pad[0], the depth
         * in pad[2]; pad[1] marks a save made since hooks are used up (older: starter pack) */
        if(io.v6.pad[1]==1) {
            for(int i=1;i<HOOK_KINDS;i++) g.hooks[i]=io.v6.lures[8+i]<=ITEM_MAX?io.v6.lures[8+i]:ITEM_MAX;
            g.hook_eq=io.v6.pad[0]<HOOK_KINDS&&(io.v6.pad[0]==HOOK_PIN||g.hooks[io.v6.pad[0]])?io.v6.pad[0]:HOOK_PIN;
            g.depth_set=io.v6.pad[2]*4;
        }
        if(io.v6.magic==SAVE_MAGIC_V6) { fish_migrate_legacy_tuna(&g); g.dirty=1; }
        if(daily) {
            int ok=io.v8.daily_day>=0;
            for(int i=0;i<DAILY_COUNT;i++) {
                const struct daily *d=&io.v8.daily[i];
                ok&=d->kind>0&&d->kind<DAY_KINDS&&d->reward<=REWARD_REPAIR&&d->need>0&&d->have<=d->need;
                ok&=d->kind!=DAY_SPECIES||(d->param<species_count&&!species_table[d->param].trash);
                ok&=d->reward!=REWARD_LURE||d->reward_item<LURE_KINDS;
                ok&=d->reward!=REWARD_BALL||d->reward_item<BALL_KINDS;
            }
            if(ok) {
                g.daily_day=io.v8.daily_day; g.daily_bonus_done=io.v8.bonus_done!=0;
                for(int i=0;i<DAILY_COUNT;i++) g.daily[i]=io.v8.daily[i];
                for(int i=0;i<MAX_SPECIES/32;i++) g.caught_today[i]=io.v8.caught_today[i];
            }
            g.sound_mode=io.v8.pad[0]==1?SOUND_OFF:io.v8.pad[0]==2?SOUND_TAKE:io.v8.pad[0]==3?SOUND_MUSIC:SOUND_JINGLES;
            g.dex_claimed=(unsigned short)(io.v8.pad[1]|io.v8.pad[2]<<8);
        }
    } else if(n==(long)sizeof io.v5 && io.v5.magic==SAVE_MAGIC_V5 && io.v5.check==fnv(&io.v5,sizeof io.v5-4)) {
        g.coins=io.v5.coins; g.total=io.v5.total;
        g.wheel_speed=io.v5.wheel_speed<3?io.v5.wheel_speed:1; g.hints=io.v5.hints!=0;
        g.scene=io.v5.scene<SCENE_COUNT?io.v5.scene:0;
        for(int i=0;i<GEAR_LINES;i++) g.gear[i]=io.v5.gear[i]<GEAR_TIERS?io.v5.gear[i]:0;
        g.rod_dur=io.v5.rod_dur<=fish_rod_max(&g)?io.v5.rod_dur:fish_rod_max(&g);
        for(int i=0;i<LURE_KINDS;i++) g.lures[i]=io.v5.lures[i]<=ITEM_MAX?io.v5.lures[i]:ITEM_MAX;
        for(int i=0;i<BALL_KINDS;i++) g.balls[i]=io.v5.balls[i]<=ITEM_MAX?io.v5.balls[i]:ITEM_MAX;
        g.lure_eq=io.v5.lure_eq<=LURE_KINDS&&(io.v5.lure_eq==0||g.lures[io.v5.lure_eq-1])?io.v5.lure_eq:0;
        g.ball_on=io.v5.ball_on<=BALL_KINDS?io.v5.ball_on:0;
        g.ball_left=g.ball_on?io.v5.ball_left:0;
        for(int i=0;i<V5_SPECIES;i++) g.rec[i]=io.v5.rec[i];
        fish_migrate_legacy_tuna(&g); g.dirty=1;
    } else if(n==(long)sizeof io.v4 && io.v4.magic==SAVE_MAGIC_V4 && io.v4.check==fnv(&io.v4,sizeof io.v4-4)) {
        g.coins=io.v4.coins; g.total=io.v4.total;
        g.wheel_speed=io.v4.wheel_speed<3?io.v4.wheel_speed:1; g.hints=io.v4.hints!=0;
        g.scene=io.v4.scene<SCENE_COUNT?io.v4.scene:0;
        for(int i=0;i<GEAR_LINES;i++) g.gear[i]=io.v4.gear[i]<GEAR_TIERS?io.v4.gear[i]:0;
        g.rod_dur=io.v4.rod_dur<=fish_rod_max(&g)?io.v4.rod_dur:fish_rod_max(&g);
        for(int i=0;i<LURE_KINDS;i++) g.lures[i]=io.v4.lures[i]<=ITEM_MAX?io.v4.lures[i]:ITEM_MAX;
        for(int i=0;i<BALL_KINDS;i++) g.balls[i]=io.v4.balls[i]<=ITEM_MAX?io.v4.balls[i]:ITEM_MAX;
        g.lure_eq=io.v4.lure_eq<=LURE_KINDS&&(io.v4.lure_eq==0||g.lures[io.v4.lure_eq-1])?io.v4.lure_eq:0;
        g.ball_on=io.v4.ball_on<=BALL_KINDS?io.v4.ball_on:0;
        g.ball_left=g.ball_on?io.v4.ball_left:0;
        for(int i=0;i<OLD_SPECIES;i++) g.rec[i]=io.v4.rec[i];
    } else if(n==(long)sizeof io.v3 && io.v3.magic==SAVE_MAGIC_V3 && io.v3.check==fnv(&io.v3,sizeof io.v3-4)) {
        g.coins=io.v3.coins; g.total=io.v3.total;
        g.wheel_speed=io.v3.wheel_speed<3?io.v3.wheel_speed:1; g.hints=io.v3.hints!=0;
        for(int i=0;i<GEAR_LINES;i++) g.gear[i]=io.v3.gear[i]<GEAR_TIERS?io.v3.gear[i]:0;
        g.scene=io.v3.pad[0]<SCENE_COUNT?io.v3.pad[0]:0;   /* pad[0]: last location */
        g.rod_dur=fish_rod_max(&g);
        for(int i=0;i<OLD_SPECIES;i++) g.rec[i]=io.v3.rec[i];
    } else if(n==(long)sizeof io.v2 && io.v2.magic==SAVE_MAGIC_V2 && io.v2.check==fnv(&io.v2,sizeof io.v2-4)) {
        g.coins=io.v2.coins; g.total=io.v2.total;
        g.wheel_speed=io.v2.wheel_speed<3?io.v2.wheel_speed:1; g.hints=io.v2.hints!=0;
        for(int i=0;i<OLD_SPECIES;i++) g.rec[i]=io.v2.rec[i];
    } else if(n==(long)sizeof io.v1 && io.v1.magic==SAVE_MAGIC_V1 && io.v1.coins<=999999u && io.v1.caught<=999999u) {
        g.coins=io.v1.coins; g.total=io.v1.caught;   /* prototype save: totals only */
    }
}
static void save(void) {
    memset(&io,0,sizeof io);
    io.v6.magic=SAVE_MAGIC_V7; io.v6.coins=g.coins; io.v6.total=g.total;
    io.v6.wheel_speed=(unsigned char)g.wheel_speed; io.v6.hints=(unsigned char)g.hints;
    io.v6.scene=(unsigned char)g.scene; io.v6.lure_eq=(unsigned char)g.lure_eq;
    for(int i=0;i<GEAR_LINES;i++) io.v6.gear[i]=g.gear[i];
    io.v6.rod_dur=(unsigned short)g.rod_dur; io.v6.ball_on=(unsigned char)g.ball_on;
    io.v6.ball_left=(unsigned short)(g.ball_left>0?g.ball_left:0);
    for(int i=0;i<LURE_KINDS;i++) io.v6.lures[i]=g.lures[i];
    for(int i=0;i<BALL_KINDS;i++) io.v6.balls[i]=g.balls[i];
    for(int i=0;i<MAX_SPECIES;i++) io.v6.rec[i]=g.rec[i];
    for(int i=1;i<HOOK_KINDS;i++) io.v6.lures[8+i]=g.hooks[i];
    io.v6.pad[0]=(unsigned char)g.hook_eq; io.v6.pad[1]=1; io.v6.pad[2]=(unsigned char)(g.depth_set/4>250?250:g.depth_set/4);
    io.v6.check=fnv(&io.v6,sizeof io.v6-4);
    io.v8.base.magic=SAVE_MAGIC_V8; io.v8.base.check=fnv(&io.v8.base,sizeof io.v8.base-4);
    io.v8.daily_day=g.daily_day; io.v8.bonus_done=(unsigned char)g.daily_bonus_done;
    io.v8.pad[0]=(unsigned char)(g.sound_mode==SOUND_OFF?1:g.sound_mode==SOUND_TAKE?2:g.sound_mode==SOUND_MUSIC?3:0);   /* 0 jingles, 1 off, 2 effects only, 3 game music */
    io.v8.pad[1]=(unsigned char)(g.dex_claimed&255); io.v8.pad[2]=(unsigned char)(g.dex_claimed>>8);   /* Fishpedia rewards paid */
    for(int i=0;i<DAILY_COUNT;i++) io.v8.daily[i]=g.daily[i];
    for(int i=0;i<MAX_SPECIES/32;i++) io.v8.caught_today[i]=g.caught_today[i];
    io.v8.check=fnv(&io.v8,sizeof io.v8-4);
    int fd=(int)sc(SYS_open,(long)SAVE_TEMP,O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC,0644,0,0,0);
    if(fd<0) { g.save_failed=1; return; }
    int ok=sc(SYS_write,fd,(long)&io.v8,sizeof io.v8,0,0,0)==(long)sizeof io.v8 && sc(SYS_fsync,fd,0,0,0,0,0)==0;
    if(sc(SYS_close,fd,0,0,0,0,0)) ok=0;
    g.save_failed=!ok || sc(SYS_rename,(long)SAVE_TEMP,(long)SAVE_FILE,0,0,0,0)!=0;
    if(g.save_failed) sc(SYS_unlink,(long)SAVE_TEMP,0,0,0,0,0);
}
static int bind_input(void) {
    struct { unsigned short family; char path[108]; } addr={1,INPUT_SOCKET};
    int fd=(int)sc(SYS_socket,1,1,0,0,0,0);
    if(fd<0) return -1;
    sc(SYS_unlink,(long)INPUT_SOCKET,0,0,0,0,0);
    if(!sc(SYS_bind,fd,(long)&addr,sizeof addr,0,0,0)) return fd;
    sc(SYS_close,fd,0,0,0,0,0); return -1;
}
static u32 millis(void) {
    long now[2]={0,0};
    sc(SYS_clock_gettime,1,(long)now,0,0,0,0);
    return (u32)now[0]*1000u+(u32)now[1]/1000000u;
}
/* Local day for daily challenges: the RTC is UTC, the zone is an index in config.ini. */
static int tz_index=TZ_DEFAULT;
static void read_timezone(void) {
    static char ini[4096];
    int fd=(int)sc(SYS_open,(long)"/mnt/data/config.ini",O_CLOEXEC,0,0,0,0);
    if(fd<0) return;
    long n=sc(SYS_read,fd,(long)ini,sizeof ini,0,0,0);
    sc(SYS_close,fd,0,0,0,0,0);
    if(n>0) tz_index=clock_parse_timezone(ini,(int)n);
    g.southern=clock_southern(tz_index);
}
static void update_day(void) {
    long now[2]={0,0};
    if(sc(SYS_clock_gettime,0,(long)now,0,0,0,0)<0) return;   /* CLOCK_REALTIME */
    int day,sec;
    clock_local_day(tz_index,(long long)(unsigned long)now[0],&day,&sec);
    fish_set_day(&g,day,sec);
}
/* ---- sound ----
 * q2app says audio=2: the game starts with the music player keeping the sound
 * and asks for it in /tmp/q2-fish.audio. Q2 Pod (with the "audio2" capability)
 * answers by replacing the file with the output device and, on Bluetooth or
 * USB, the volume; "music" gives the sound back (internals.md, "A game that
 * switches the sound"). While the game has it, q2-fish-sfx, a small program
 * linked against the Q2's alsa-lib, plays the effects the game queues. */
#define AUDIO_FILE "/tmp/q2-fish.audio"
#define AUDIO_TEMP "/tmp/q2-fish.audio.new"
#define SFX_WORKER q2_app_path("q2-fish-sfx")
static char **env_vars;
static int audio_caps, sfx_fd=-1, sfx_pid=-1, asked_ms, sfx_jingle;
static unsigned read_text(const char *path,char *out,unsigned size) {
    int fd=(int)sc(SYS_open,(long)path,O_CLOEXEC,0,0,0,0);
    if(fd<0) return 0;
    long n=sc(SYS_read,fd,(long)out,size-1,0,0,0);
    sc(SYS_close,fd,0,0,0,0,0);
    unsigned used=n>0?(unsigned)n:0;
    out[used]=0;
    return used;
}
static int has_word(const char *text,const char *word) {
    for(const char *p=text;*p;p++) {
        if(p!=text && p[-1]!=' ' && p[-1]!='\n' && p[-1]!='\t') continue;
        int i=0;
        while(word[i] && p[i]==word[i]) i++;
        if(!word[i] && (!p[i]||p[i]==' '||p[i]=='\n'||p[i]=='\t')) return 1;
    }
    return 0;
}
static void audio_request(const char *what) {
    int fd=(int)sc(SYS_open,(long)AUDIO_TEMP,O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC,0644,0,0,0);
    if(fd<0) return;
    unsigned n=0; while(what[n]) n++;
    sc(SYS_write,fd,(long)what,n,0,0,0);
    sc(SYS_close,fd,0,0,0,0,0);
    sc(SYS_rename,(long)AUDIO_TEMP,(long)AUDIO_FILE,0,0,0,0);
}
static void sfx_stop(void) {
    if(sfx_fd>=0) { sc(SYS_close,sfx_fd,0,0,0,0,0); sfx_fd=-1; }   /* the worker ends when this closes */
    if(sfx_pid>0) {
        long status=0;
        for(int i=0;i<40;i++) {                                     /* up to 200 ms, then make sure */
            if(sc(SYS_wait4,sfx_pid,(long)&status,1,0,0,0)==sfx_pid) { sfx_pid=-1; return; }
            struct { int fd; short events,revents; } none={-1,0,0};
            sc(SYS_poll,(long)&none,1,5,0,0,0);
        }
        sc(SYS_kill,sfx_pid,9,0,0,0,0);
        sc(SYS_wait4,sfx_pid,(long)&status,0,0,0,0);
        sfx_pid=-1;
    }
}
/* answer: "DEVICE" or "DEVICE VOLUME" */
static int sfx_start(char *answer) {
    char *dev=answer,*vol=0;
    for(char *p=answer;*p;p++) {
        if(*p=='\n'||*p=='\r') { *p=0; break; }
        if(*p==' ' && !vol) { *p=0; vol=p+1; }
    }
    if(!*dev) return 0;
    int fd[2];
    if(sc(SYS_socketpair,1,1,0,(long)fd,0,0)) return 0;        /* AF_UNIX, SOCK_STREAM */
    long pid=sc(SYS_fork,0,0,0,0,0,0);
    if(pid==0) {
        sc(SYS_close,fd[0],0,0,0,0,0);
        char digits[12]; unsigned n=(unsigned)fd[1],i=sizeof digits-1;
        digits[i]=0; do { digits[--i]=(char)('0'+n%10); n/=10; } while(n);
        if(sfx_jingle) digits[--i]='j';                             /* play what comes, then exit */
        const char *argv[]={SFX_WORKER,digits+i,dev,vol,0};
        sc(SYS_execve,(long)SFX_WORKER,(long)argv,(long)env_vars,0,0,0);
        sc(SYS_exit_group,127,0,0,0,0,0);
        for(;;) {}
    }
    sc(SYS_close,fd[1],0,0,0,0,0);
    if(pid<0) { sc(SYS_close,fd[0],0,0,0,0,0); return 0; }
    sfx_fd=fd[0]; sfx_pid=(int)pid;
    return 1;
}
/* JINGLES asks for the sound only when a jingle is due, keeps the jingles
 * that come while it waits, and starts the worker in jingle mode ("jFD"),
 * which exits once they have played; the sound then goes straight back. */
static unsigned char jingles[8];
static int jingle_n, music_sent=-1;
static void sound_update(u32 now) {
    int mode=g.sound_mode;
    if(mode==SOUND_JINGLES)                                     /* collect what is due */
        for(int i=0;i<g.sfx_n;i++) if(fish_sfx_jingle(g.sfx_q[i]) && jingle_n<(int)sizeof jingles) jingles[jingle_n++]=g.sfx_q[i];
    switch(g.audio_status) {
    case AUDIO_OLD_FIRMWARE:
    case AUDIO_FAILED:                                          /* a mode change tries again */
        if(mode==SOUND_OFF) g.audio_status=AUDIO_MUSIC;
        jingle_n=0;
        break;
    case AUDIO_MUSIC:
        if(mode==SOUND_OFF || (mode==SOUND_JINGLES && !jingle_n)) break;
        if(!audio_caps) { g.audio_status=AUDIO_OLD_FIRMWARE; break; }
        audio_request("game\n"); asked_ms=(int)now; g.audio_status=AUDIO_ASKING;
        break;
    case AUDIO_ASKING: {
        char answer[96];
        unsigned n=read_text(AUDIO_FILE,answer,sizeof answer);
        int jingle=mode==SOUND_JINGLES, want=mode==SOUND_TAKE || mode==SOUND_MUSIC || (jingle && jingle_n);
        if(n && !(answer[0]=='g'&&answer[1]=='a'&&answer[2]=='m'&&answer[3]=='e')) {
            sfx_jingle=jingle;
            if(want && sfx_start(answer)) g.audio_status=jingle?AUDIO_JINGLE:AUDIO_EFFECTS;
            else { audio_request("music\n"); g.audio_status=want?AUDIO_FAILED:AUDIO_MUSIC; jingle_n=0; }
        } else if(now-(u32)asked_ms>3000u) {                 /* no answer: leave the music alone */
            sc(SYS_unlink,(long)AUDIO_FILE,0,0,0,0,0);
            g.audio_status=AUDIO_FAILED; jingle_n=0;
        }
        break;
    }
    case AUDIO_EFFECTS:
    case AUDIO_JINGLE: {
        int jingle=g.audio_status==AUDIO_JINGLE;
        long status=0;
        int dead=sfx_pid<=0 || sc(SYS_wait4,sfx_pid,(long)&status,1,0,0,0)==sfx_pid;
        if(dead) sfx_pid=-1;
        int keep=jingle?mode==SOUND_JINGLES:mode==SOUND_TAKE||mode==SOUND_MUSIC;
        if(!keep || dead) {
            int done=jingle && dead && status==0;            /* jingles played: a normal end */
            sfx_stop();
            audio_request("music\n");
            g.audio_status=dead&&keep&&!done?AUDIO_FAILED:AUDIO_MUSIC;
            if(!done) jingle_n=0;                            /* jingles that came late go next */
        }
        break;
    }
    }
    if(sfx_fd>=0 && g.audio_status==AUDIO_EFFECTS) {
        int track=mode==SOUND_MUSIC?fish_music(&g):MUS_NONE;   /* the soundtrack, as the screen changes */
        if(track!=music_sent) {
            unsigned char b=(unsigned char)(WIRE_MUSIC|track);
            if(sc(SYS_send,sfx_fd,(long)&b,1,0x4040,0,0)==1) music_sent=track;
        }
        if(g.sfx_n) sc(SYS_send,sfx_fd,(long)g.sfx_q,g.sfx_n,0x4040,0,0);  /* MSG_DONTWAIT|MSG_NOSIGNAL */
    } else music_sent=-1;                                    /* a new worker starts silent */
    if(sfx_fd>=0 && g.audio_status==AUDIO_JINGLE && jingle_n) {
        sc(SYS_send,sfx_fd,(long)jingles,jingle_n,0x4040,0,0);
        jingle_n=0;
    }
    g.sfx_n=0;
}
int q2_main(int argc, char **argv) {
    env_vars=argv+argc+1;
    q2_app_dir_init(argc, argv);
    unsigned var[40]={0}, fix[17]={0};
    int fb=(int)sc(SYS_open,(long)"/dev/fb0",O_RDWR|O_CLOEXEC,0,0,0,0);
    if(fb<0) return 1;
    if(sc(SYS_ioctl,fb,FBIOGET_VSCREENINFO,(long)var,0,0,0)||sc(SYS_ioctl,fb,FBIOGET_FSCREENINFO,(long)fix,0,0,0)) goto fail;
    unsigned stride=fix[11]/sizeof(u32), front=var[5];
    if(var[0]!=HEIGHT||var[1]!=WIDTH||var[4]||var[6]!=32||var[8]!=16||fix[11]%4||stride<HEIGHT) goto fail;
    unsigned rows=fix[5]/fix[11]; if(rows>var[3]) rows=var[3];
    if(rows<WIDTH||front>rows-WIDTH) goto fail;
    long mapped=sc(SYS_mmap,0,(long)fix[5],3,1,fb,0);
    if(mapped<0 && mapped>=-4095) goto fail;
    u32 *memory=(u32 *)mapped;
    int input=bind_input();
    if(input<0) { sc(SYS_munmap,mapped,(long)fix[5],0,0,0,0); goto fail; }
    fish_init(&g,millis()); load(); fish_dex_check(&g); render_init();   /* rewards a save earned before they existed */
    read_timezone(); update_day();
    { static char caps[1024]; read_text("/tmp/q2-addon.caps",caps,sizeof caps); audio_caps=has_word(caps,"audio2");
      int w=(int)sc(SYS_open,(long)SFX_WORKER,O_CLOEXEC,0,0,0,0);
      if(w<0) audio_caps=0; else sc(SYS_close,w,0,0,0,0,0); }
    sc(SYS_unlink,(long)AUDIO_FILE,0,0,0,0,0);
    u32 last_clock=millis(), last_zone=last_clock;
    unsigned visible=front; int pan=rows>=2*WIDTH&&(front==0||front==WIDTH);
    struct { int fd; short events,revents; } p={input,1,0};
    u32 last=millis(); unsigned accum=0; /* in ms*TICK_HZ */
    while(g.state!=ST_EXIT) {
        u32 now=millis(), elapsed=now-last; last=now;
        if(elapsed>200) elapsed=200;
        accum+=elapsed*TICK_HZ;
        while(accum>=1000) { fish_tick(&g); accum-=1000; }
        if(now-last_zone>=600000u) { read_timezone(); last_zone=now; }   /* the zone may change in Settings */
        if(now-last_clock>=1000u) { update_day(); last_clock=now; }
        sound_update(now);
        if(g.dirty) { save(); g.dirty=0; }
        if(pan) {
            unsigned back=visible?0:WIDTH;
            fish_render(&g,memory+back*stride,stride);
            var[5]=back;
            if(!sc(SYS_ioctl,fb,FBIOPAN_DISPLAY,(long)var,0,0,0)) visible=back;
            else pan=0;
        }
        if(!pan) fish_render(&g,memory+visible*stride,stride);
        long ready=sc(SYS_poll,(long)&p,1,(long)((1000-accum)/TICK_HZ),0,0,0);
        if(ready<0 && ready!=-4) break;
        if(ready>0 && (p.revents&1)) {
            for(int i=0;i<16;i++) {
                char msg[64]; long n=sc(SYS_recv,input,(long)msg,sizeof msg-1,MSG_DONTWAIT,0,0);
                if(n<=0) break;
                msg[n]=0; fish_input(&g,msg);
                if(g.state==ST_EXIT) break;
            }
        }
    }
    sfx_stop();   /* Q2 Pod gives the music its sound back when the game ends */
    if(g.dirty) save();
    if(visible!=front) { var[5]=front; sc(SYS_ioctl,fb,FBIOPAN_DISPLAY,(long)var,0,0,0); }
    sc(SYS_close,input,0,0,0,0,0); sc(SYS_unlink,(long)INPUT_SOCKET,0,0,0,0,0);
    sc(SYS_munmap,mapped,(long)fix[5],0,0,0,0); sc(SYS_close,fb,0,0,0,0,0);
    return g.state==ST_EXIT?0:1;
fail:
    sc(SYS_close,fb,0,0,0,0,0); return 1;
}
