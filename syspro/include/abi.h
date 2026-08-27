#ifndef HELLO_KERNEL_ABI_H
#define HELLO_KERNEL_ABI_H

struct hello_msg {
    int  id;
    char text[32];
};

#ifdef __KERNEL__
#include <linux/ioctl.h>
#else
#include <sys/ioctl.h> 
#endif

#define DEVICE_NAME "hello_kernel"
#define DEVICE_PATH "/dev/hello_kernel"
#define CLASS_NAME  "hello"

#define IOCTL_MAGIC 'h'
 
#define IOCTL_PRINT _IO(IOCTL_MAGIC, 1) // 단순한 명령어 실행하기
#define IOCTL_GET_ID _IOR(IOCTL_MAGIC, 2, int) // 커널에서 사용자 공간으로 데이터 읽기
#define IOCTL_SET_ID _IOW(IOCTL_MAGIC, 3, int) // 사용자 공간에서 커널로 데이터 쓰기
#define IOCTL_EXCHANGE_MSG _IOWR(IOCTL_MAGIC, 4, struct hello_msg)  // 구조체 기반 데이터 교환하기

#endif 