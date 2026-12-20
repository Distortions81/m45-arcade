/* Test cartridge for recording complete stereo performances of all 13
   arrangements, with one silent second between them. No gameplay bypass
   exists in the game ROM. Reuses its boot and audio drivers unchanged. */
#include "game.h"
#include "score.h"
extern void wait_vblank(void);
int main(void){
    audio_init(60);
    *(volatile u16*)0xc00004=0x8144;
    for(int j=0;j<120;j++)wait_vblank();
    for(int i=0;i<TRACKS;i++){
        int frames=(256*900+tempos[i]-1)/tempos[i];
        for(int j=0;j<frames;j++){
            wait_vblank();music_tick(i,4,0,0);
        }
        silence();
        for(int j=0;j<60;j++)wait_vblank();
    }
    for(;;)wait_vblank();
}
