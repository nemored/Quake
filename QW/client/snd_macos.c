#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <OpenAL/OpenAL.h>
#include <stdio.h>
#include "quakedef.h"

#define AUDIO_BUFFER_SIZE 4096

ALuint buffer;
ALCdevice *dev;
int audio_fd;
int snd_inited;

static int tryrates[] = { 11025, 22051, 44100, 8000 };

qboolean SNDDMA_Init(void)
{

	int rc;
    int fmt;
	int tmp;
    int i;
    char *s;
	int caps;
	ALint value;

	snd_inited = 0;

// open /dev/dsp, confirm capability to mmap, and get size of dma buffer

	alGetError();
	dev = alcOpenDevice(0);
	if (!dev) {
		Con_Printf("Could not open default OpenAL device\n");
		return 0;
	}

	alGetError();
	alGenBuffers(1, &buffer);
	if (alGetError()) {
		Con_Printf("Unable to create OpenAL buffer\n");
		return 0;
	}
    
	shm = &sn;
    shm->splitbuffer = 0;

// set sample bits & speed

    s = getenv("QUAKE_SOUND_SAMPLEBITS");
    if (s) shm->samplebits = atoi(s);
	else if ((i = COM_CheckParm("-sndbits")) != 0)
		shm->samplebits = atoi(com_argv[i+1]);
	if (shm->samplebits != 16 && shm->samplebits != 8)
    {
        shm->samplebits = 16;
    }

    s = getenv("QUAKE_SOUND_SPEED");
    if (s) shm->speed = atoi(s);
	else if ((i = COM_CheckParm("-sndspeed")) != 0)
		shm->speed = atoi(com_argv[i+1]);
    else
    {
        shm->speed = tryrates[2];
    }

    s = getenv("QUAKE_SOUND_CHANNELS");
    if (s) shm->channels = atoi(s);
	else if ((i = COM_CheckParm("-sndmono")) != 0)
		shm->channels = 1;
	else if ((i = COM_CheckParm("-sndstereo")) != 0)
		shm->channels = 2;
    else shm->channels = 2;

	
	shm->samples = AUDIO_BUFFER_SIZE;
	shm->buffer = malloc(AUDIO_BUFFER_SIZE);
	shm->submission_chunk = 1;

	shm->samplepos = 0;

	snd_inited = 1;
	return 1;

}

int SNDDMA_GetDMAPos(void)
{

	// TODO: I don't feel like figuring this out right now;

	return 0;
}

void SNDDMA_Shutdown(void)
{
	if (snd_inited)
	{
		alDeleteBuffers(1, &buffer);
		alcCloseDevice(dev);
	}
}

/*
==============
SNDDMA_Submit

Send sound to device if buffer isn't really the dma buffer
===============
*/
void SNDDMA_Submit(void)
{
	ALenum format;

	switch (shm->samplebits)
	{
	case 8:
		if (shm->channels > 1) format = AL_FORMAT_STEREO8;
		else format = AL_FORMAT_MONO8;
		break;
	case 16:
		if (shm->channels > 1) format = AL_FORMAT_STEREO16;
		else format = AL_FORMAT_MONO16;
	
	default:
		break;
	}

	alGetError();
	alBufferData(buffer, format, shm->buffer, AUDIO_BUFFER_SIZE, shm->speed);
	if (alGetError() != AL_NO_ERROR) {
		Con_Printf("Sound failed!\n");
		SNDDMA_Shutdown();
	}
}

