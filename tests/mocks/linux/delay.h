#ifndef _MOCK_LINUX_DELAY_H
#define _MOCK_LINUX_DELAY_H

static inline void msleep(unsigned int msecs)
{
	(void)msecs;
}

#endif
