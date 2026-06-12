#ifndef _MOCK_LINUX_BITOPS_H
#define _MOCK_LINUX_BITOPS_H

#define BIT(nr) (1U << (nr))
#define GENMASK(h, l) (((1U << ((h) - (l) + 1)) - 1) << (l))

#endif
