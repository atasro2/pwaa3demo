#include "global.h"
#include "sound.h"
#include "debug.h"
#include "m4a.h"

extern struct MusicPlayerInfo gMPlayInfo_BGM;
extern struct MusicPlayerInfo gMPlayInfo_SE1;
extern struct MusicPlayerInfo gMPlayInfo_SE2;
extern struct MusicPlayerInfo gMPlayInfo_SE3;

bool32 IsLoopedSE(u32 songNum);

void ResetSoundControl() // Bgm_init
{
    gMain.soundStatus = SOUND_STATUS_BGM_STOPPED;
    gMain.bgmFadeVolume = 0x100 * 10;
    gMain.bgmVolume = 0x100 * 10;
    gMain.bgmFadeAmount = 0;
    gMain.currentPlayingBgm = 0xFF-1;
    gMain.currentlyPlayingSfx = 0;
    gMain.currentlyPlayingLoopedSfx = 0;
}

bool32 IsLoopedSE(u32 songNum)
{
    static s16 loopedSfxTable[] = 
    {106, 107, 133, 137,
     140, 145, 146, 149,
     151, 152, 156, 163,
     164, 171, 174, -1};
    u32 i;

    for(i = 0; loopedSfxTable[i] != -1; i++)
    {
        if(songNum == loopedSfxTable[i])
            return TRUE;
    }
    return FALSE;
}

void PlaySE(u32 songNum) // Se_play?
{
    struct Main * main = &gMain;
    if(!(main->soundFlags & SOUND_FLAG_DISABLE_SE))
    {
        m4aSongNumStart(songNum);
        gMain.currentlyPlayingSfx = songNum;
        if(IsLoopedSE(songNum))
            gMain.currentlyPlayingLoopedSfx = songNum;
    }
}

void StopSE(u32 songNum)
{
    m4aSongNumStop(songNum);
    gMain.currentlyPlayingSfx = 0;
    if(IsLoopedSE(songNum))
        gMain.currentlyPlayingLoopedSfx = 0;
}

void FadeOutSE(u32 songNum, u32 speed)
{
    
    m4aMPlayFadeOut(gMPlayTable[gSongTable[songNum].ms].info, speed / 16);
    if(IsLoopedSE(songNum))
        gMain.currentlyPlayingLoopedSfx = 0;
}

void ChangeTrackVolumeBySongNum(u32 songNum, u32 vol)
{
    m4aMPlayVolumeControl(gMPlayTable[gSongTable[songNum].ms].info, 0xFFFF, vol);
}

bool32 IsSongPlaying(u32 songNum) // unreferenced
{
    if(!(gMPlayTable[gSongTable[songNum].ms].info->status & MUSICPLAYER_STATUS_TRACK))
        return FALSE;
    else
        return TRUE;
}

void PlayBGM(u32 songNum) // Bgm_play
{
    struct Main * main = &gMain;
    if(!(main->soundFlags & SOUND_FLAG_DISABLE_BGM))
    {
        if((main->soundStatus & SOUND_STATUS_BGM_FADING_OUT))
            m4aSongNumStart(songNum);
        else
            m4aSongNumStartOrChange(songNum);
        main->currentPlayingBgm = songNum;
        main->bgmVolume = 0x100 * 10;
        main->soundStatus = SOUND_STATUS_BGM_PLAYING;
    }
}

void PauseBGM(void) // Bgm_pause
{
    struct Main * main = &gMain;
    if(main->soundStatus & SOUND_STATUS_BGM_PLAYING)
    {
        m4aMPlayStop(&gMPlayInfo_BGM);
        main->soundStatus &= ~SOUND_STATUS_BGM_PLAYING;
        main->soundStatus |= SOUND_STATUS_BGM_PAUSED;
        if(main->soundStatus & SOUND_STATUS_BGM_FADING_OUT)
        {
            main->soundStatus |= SOUND_STATUS_BGM_STOPPED;
            m4aMPlayVolumeControl(&gMPlayInfo_BGM, 0xFFFF, 4);
        }
    }
    else
    {
        main->soundStatus |= SOUND_STATUS_BGM_STOPPED;
    }
}

void StopBGM(void) // Bgm_stop
{
    struct Main * main = &gMain;
    if((main->soundStatus & SOUND_STATUS_BGM_STOPPED) == 0)
    {
        m4aMPlayStop(&gMPlayInfo_BGM);
        main->soundStatus = SOUND_STATUS_BGM_STOPPED;
        main->currentPlayingBgm = 0xFF;
    }
}

void UnpauseBGM(void) // Bgm_continue
{
    if(gMain.soundStatus & SOUND_STATUS_BGM_PAUSED)
    {
        if((gMain.soundStatus & SOUND_STATUS_BGM_STOPPED) == 0)
        {
            if(gMain.currentPlayingBgm == 0xF0)
            {
                s32 vol = gMain.bgmVolume;
                FadeInBGM(30, 0xF0);
                SetBGMVolume(vol / 10, 64);
            }
            else
            {
                m4aMPlayContinue(&gMPlayInfo_BGM);
                gMain.soundStatus &= ~SOUND_STATUS_BGM_PAUSED;
                gMain.soundStatus |= SOUND_STATUS_BGM_PLAYING;
            }
        }
        else
        {
            gMain.soundStatus &= ~SOUND_STATUS_BGM_STOPPED;
        }
    }
}

void FadeOutBGM(u32 fadeTime) // Bgm_fadeout
{
    struct Main * main = &gMain;
    if(main->soundStatus & SOUND_STATUS_BGM_PLAYING)
    {
        m4aMPlayFadeOutTemporarily(&gMPlayInfo_BGM, fadeTime/16);
        main->soundStatus = SOUND_STATUS_BGM_FADING_OUT | SOUND_STATUS_BGM_PLAYING;
    }
}

void FadeInBGM(u32 fadeTime, u32 songNum) // Bgm_fadein
{
    struct Main * main = &gMain;
    if(!(main->soundFlags & SOUND_FLAG_DISABLE_BGM))
    {
        if(main->currentPlayingBgm == songNum && (main->soundStatus & SOUND_STATUS_BGM_STOPPED))
        {
            if(main->soundStatus & SOUND_STATUS_BGM_PAUSED)
            {
                main->soundStatus &= ~(SOUND_STATUS_BGM_FADING_OUT | SOUND_STATUS_BGM_STOPPED);
                m4aSongNumStart(songNum);
                m4aMPlayImmInit(&gMPlayInfo_BGM);
                m4aMPlayStop(&gMPlayInfo_BGM);
                return;
            }
            return;
        }
        else
        {
            if(songNum == 255)
            {
                if(main->soundStatus & SOUND_STATUS_BGM_STOPPED)
                {
                    if(main->soundStatus & SOUND_STATUS_BGM_PAUSED)
                    {
                        main->soundStatus &= ~SOUND_STATUS_BGM_STOPPED;
                        if(main->soundStatus & SOUND_STATUS_BGM_FADING_OUT)
                            UnpauseBGM();
                    }
                    return;
                }
                else
                {
                    if(main->soundStatus & SOUND_STATUS_BGM_FADING_OUT)
                    {
                        m4aMPlayFadeIn(&gMPlayInfo_BGM, fadeTime/16);
                        main->soundStatus = SOUND_STATUS_BGM_PLAYING;
                        return;
                    }
                    else
                    {
                        UnpauseBGM();
                    }
                }
            }
            else
            {
                PlayBGM(songNum);
                m4aMPlayImmInit(&gMPlayInfo_BGM);
            }
        }
        if(fadeTime == 0)
            return;

        main->bgmFadeAmount = (main->bgmFadeVolume / fadeTime) + 1;
        main->soundStatus = SOUND_STATUS_BGM_FADING | SOUND_STATUS_BGM_PLAYING;
        main->bgmVolume = 4 * 10;
    }
}

void UpdateBGMFade(void) // Bgm_fade_main
{
    struct Main * main = &gMain;
    if((main->soundStatus & (SOUND_STATUS_BGM_STOPPED | SOUND_STATUS_BGM_PAUSED)) == 0)
    {
        if(main->bgmFadeAmount != 0)
        {
            main->bgmVolume += main->bgmFadeAmount;
            if(main->bgmFadeAmount > 0)
            {
                if(main->bgmVolume > main->bgmFadeVolume)
                {
                    main->bgmVolume = main->bgmFadeVolume;
                    main->bgmFadeAmount = 0;
                    main->soundStatus = SOUND_STATUS_BGM_PLAYING;
                }
            }
            else
            {
                if(main->bgmVolume < main->bgmFadeVolume)
                {
                    main->bgmVolume = main->bgmFadeVolume;
                    main->bgmFadeAmount = 0;
                    main->soundStatus = SOUND_STATUS_BGM_PLAYING;
                }
            }
            m4aMPlayVolumeControl(&gMPlayInfo_BGM, 0xFFFF, (main->bgmVolume / 10) & 0x1FC);
            return;
        }
        else
        {
            if(gMPlayInfo_BGM.status & MUSICPLAYER_STATUS_PAUSE)
                main->soundStatus = SOUND_STATUS_BGM_PAUSED;
        }
    }
}

void ChangeTrackVolume(u32 track, u32 volume) // unused
{
    if (volume < 4) 
        volume = 4;
        
    if(track & 1)
    {
        m4aMPlayVolumeControl(&gMPlayInfo_BGM, 0xFFFF, volume & 0x1FC);
        gMain.bgmVolume = volume * 10;
    }
    if(track & 2)
        m4aMPlayVolumeControl(&gMPlayInfo_SE1, 0xFFFF, volume & 0x1FC);
    if(track & 4)
        m4aMPlayVolumeControl(&gMPlayInfo_SE2, 0xFFFF, volume & 0x1FC);
}

void SetBGMVolume(u32 volume, s32 fadeTime) // Bgm_volume_set
{
    struct Main * main = &gMain;
    if((main->soundStatus & (SOUND_STATUS_BGM_STOPPED | SOUND_STATUS_BGM_PAUSED)) == 0)
    {
        if(volume > 256)
        {
            volume = 256;
        }
        else if(volume < 4)
        {
            volume = 4;
        }
        if(fadeTime != 0)
        {
            main->bgmFadeVolume = volume * 10;
            main->bgmFadeAmount = ((main->bgmFadeVolume - main->bgmVolume) / fadeTime);
            main->soundStatus |= SOUND_STATUS_BGM_FADING;
        }
        else
        {
            m4aMPlayVolumeControl(&gMPlayInfo_BGM, 0xFFFF, volume & 0x1FC);
            main->bgmVolume = volume * 10;        
        }
    }
}

void ChangeTrackPanning(u32 track, u32 pan) // unused
{
    if(track & 1)
    {
        m4aMPlayPanpotControl(&gMPlayInfo_BGM, 0xFFFF, pan);
    }
    if(track & 2)
    {
        m4aMPlayPanpotControl(&gMPlayInfo_SE1, 0xFFFF, pan);
    }
    if(track & 4)
    {
        m4aMPlayPanpotControl(&gMPlayInfo_SE2, 0xFFFF, pan);
    }
}

void DebugSoundInit(struct DebugContext * debug) {
    struct SoundDebug *sound = &debug->menu.sound;
    gIORegisters.lcd_dispcnt &= ~(DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON);
    sound->playingBgm = 0;
    sound->selectedBgm = 0;
    sound->selectedSfx = 0;
    sound->selectedVolume = 0x100;
    sound->unkA = 0x100;
    sound->selectedPanning = 0;
    sound->unkE = 0;
    PauseBGM();
    ResetSoundControl();
    debug->currentSubMenuProcess++;
    DebugPrintString("SOUND TEST", 10, 3);
    DebugPrintString("START TO EXIT", 9, 17);
}

#define SCROLL_FAST_WITH_B(lval, changeSign) \
    if (gJoypad.heldKeys & B_BUTTON) {       \
        (lval) += 10 * (changeSign);         \
    } else {                                 \
        (lval) += 1 * (changeSign);          \
    }

void DebugSoundMain(struct DebugContext *ctx) {
	struct SoundDebug *sound = &ctx->menu.sound;

	if (gJoypad.pressedKeys & DPAD_UP) {
		--sound->selectedOption;
	} else if (gJoypad.pressedKeys & DPAD_DOWN) {
		++sound->selectedOption;
	}

	if (sound->selectedOption < 0) {
		sound->selectedOption = 3;
	} else if (sound->selectedOption > 3) {
		sound->selectedOption = 0;
	}

	switch (sound->selectedOption) {
		case 0:
			if (gJoypad.pressedKeys & DPAD_LEFT) {
				SCROLL_FAST_WITH_B(sound->selectedSfx, -1)
				if (sound->selectedSfx < 0) {
					sound->selectedSfx = 321;
				}
			} else if (gJoypad.pressedKeys & DPAD_RIGHT) {
				SCROLL_FAST_WITH_B(sound->selectedSfx, 1)
				if (sound->selectedSfx > 321) {
					sound->selectedSfx = 0;
				}
			} else if (gJoypad.pressedKeys & A_BUTTON) {
				PlaySE(sound->selectedSfx + 42);
			}
			DebugPrintString("<-  SELECT", 11, 12);
			DebugPrintString("->  SELECT", 11, 13);
			DebugPrintString("A   PLAY  ", 11, 14);
			DebugPrintString("B   +10   ", 11, 15);
			break;
		case 1:
			if (gJoypad.pressedKeys & DPAD_LEFT) {
				SCROLL_FAST_WITH_B(sound->selectedBgm, -1)
				if (sound->selectedBgm < 0) {
					sound->selectedBgm = 249;
				}
				if (sound->selectedBgm >= 42 && sound->selectedBgm < 201) {
					sound->selectedBgm = 249;
				}
			} else if (gJoypad.pressedKeys & DPAD_RIGHT) {
				SCROLL_FAST_WITH_B(sound->selectedBgm, 1)
				if (sound->selectedBgm > 249) {
					sound->selectedBgm = 0;
				}
				if (sound->selectedBgm >= 42 && sound->selectedBgm < 201) {
					sound->selectedBgm = 201;
				}
			} else if (gJoypad.pressedKeys & A_BUTTON) {
				if (sound->playingBgm != sound->selectedBgm) {
					FadeOutBGM(120);
					++ctx->currentSubMenuProcess;
				} else if (gMPlayInfo_BGM.status & MUSICPLAYER_STATUS_PAUSE) {
					if (gMPlayInfo_BGM.status & MUSICPLAYER_STATUS_TRACK) {
						UnpauseBGM();
					} else {
						PlayBGM(sound->selectedBgm);
						m4aMPlayImmInit(&gMPlayInfo_BGM);
						ChangeTrackVolume(1, sound->selectedVolume);
						ChangeTrackPanning(1, sound->selectedPanning);
					}
				} else {
					PauseBGM();
				}
			} else if (gJoypad.pressedKeys & L_BUTTON) {
				FadeOutBGM(20);
			} else if (gJoypad.pressedKeys & R_BUTTON) {
				if (gJoypad.heldKeys & B_BUTTON) {
					FadeInBGM(120, 255);
				} else {
					FadeInBGM(120, sound->selectedBgm);
				}
			}
			DebugPrintString("<-  SELECT", 11, 12);
			DebugPrintString("->  SELECT", 11, 13);
			DebugPrintString("B   +10   ", 11, 15);
			if (!(gMPlayInfo_BGM.status & MUSICPLAYER_STATUS_PAUSE) && sound->playingBgm == sound->selectedBgm) {
				DebugPrintString("A   PAUSE ", 11, 14);
			} else {
				DebugPrintString("A   PLAY  ", 11, 14);
			}
			break;
		case 2:
			if ((gJoypad.heldKeys & DPAD_LEFT) || (gJoypad.pressedKeys & L_BUTTON)) {
				SCROLL_FAST_WITH_B(sound->selectedVolume, -1)
				if (sound->selectedVolume < 4) {
					sound->selectedVolume = 4;
				}
				ChangeTrackVolume(1, sound->selectedVolume);
			} else if ((gJoypad.heldKeys & DPAD_RIGHT) || (gJoypad.pressedKeys & R_BUTTON)) {
				SCROLL_FAST_WITH_B(sound->selectedVolume, 1)
				if (sound->selectedVolume > 510) {
					sound->selectedVolume = 510;
				}
				ChangeTrackVolume(1, sound->selectedVolume);
			}

			if (gJoypad.pressedKeys & A_BUTTON) {
				sound->selectedVolume = 256;
				ChangeTrackVolume(1, sound->selectedVolume);
			}

			DebugPrintString("<-  DOWN  ", 11, 12);
			DebugPrintString("->  UP    ", 11, 13);
			DebugPrintString("A DEFAULT ", 11, 14);
			DebugPrintString("B   +10   ", 11, 15);
			break;
		case 3:
			if (gJoypad.heldKeys & DPAD_LEFT) {
				SCROLL_FAST_WITH_B(sound->selectedPanning, -1)
				if (sound->selectedPanning < -128) {
					sound->selectedPanning = -128;
				}
				ChangeTrackPanning(1, sound->selectedPanning);
			} else if (gJoypad.heldKeys & DPAD_RIGHT) {
				SCROLL_FAST_WITH_B(sound->selectedPanning, 1)
				if (sound->selectedPanning > 127) {
					sound->selectedPanning = 127;
				}
				ChangeTrackPanning(1, sound->selectedPanning);
			} else if (gJoypad.pressedKeys & A_BUTTON) {
                sound->selectedPanning = 0;
                ChangeTrackPanning(1, sound->selectedPanning);
            }
			DebugPrintString("<-  LEFT  ", 11, 12);
			DebugPrintString("->  RIGHT ", 11, 13);
			DebugPrintString("A  CENTER ", 11, 14);
			DebugPrintString("B   +10   ", 11, 15);
			break;
	}

	DebugPrintString(" SE        ", 5, 5);
	nullsub_6(sound->selectedSfx, 10, 5, 2);

	DebugPrintString(" BGM       ", 5, 6);
	DebugPrintInt(sound->selectedBgm, 10, 6);

	DebugPrintString(" VOL       ", 5, 7);
    DebugPrintInt(sound->selectedVolume / 50 ?: sound->selectedVolume != 4 || sound->selectedVolume < 0, 10, 7);
    
    DebugPrintString(" PAN L             R", 5, 8);
	DebugPrintString("*", sound->selectedPanning / 20 + 17, 8);
	if (gMPlayInfo_BGM.status & MUSICPLAYER_STATUS_PAUSE) {
		if(gMPlayInfo_BGM.status & MUSICPLAYER_STATUS_TRACK) {
            DebugPrintString("PAUSE ", 15, 6);
        } else {
            DebugPrintString("STOP  ", 15, 6);    
        }
	} else {
		DebugPrintString("PLAY ", 15, 6);
	}
	DebugPrintString(">", 5, 5 + sound->selectedOption);
}

void DebugSoundStartBgmPlayback(struct DebugContext *ctx) {
	struct SoundDebug *sound = &ctx->menu.sound;

    if(!(gMPlayInfo_BGM.status & MUSICPLAYER_STATUS_PAUSE) && gMPlayInfo_BGM.status & MUSICPLAYER_STATUS_TRACK)
        return;
    PlayBGM(sound->selectedBgm);
    m4aMPlayImmInit(&gMPlayInfo_BGM);
    ChangeTrackVolume(1, sound->selectedVolume);
    ChangeTrackPanning(1, sound->selectedPanning);
    sound->playingBgm = sound->selectedBgm;
    ctx->currentSubMenuProcess--;
}

void (*gDebugSoundProcessStates[])(struct DebugContext *ctx) = {
    DebugSoundInit,
    DebugSoundMain,
    DebugSoundStartBgmPlayback

};

void DebugSubMenuSoundMain(struct DebugContext *ctx) {
    if (gJoypad.pressedKeys & START_BUTTON)
        gMain.process[GAME_PROCESS_STATE] = 3;
    gDebugSoundProcessStates[ctx->currentSubMenuProcess](ctx);
}