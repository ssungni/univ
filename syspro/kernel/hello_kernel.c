#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/ioctl.h>

#include "../include/abi.h"

#define STUDENT_ID 202224210 // Don't modify

MODULE_LICENSE("GPL");
MODULE_AUTHOR("KIM SEONG EUN");
MODULE_DESCRIPTION("Hello Kernel ioctl example (IO/IOR/IOW/IOWR + ABI)");
MODULE_VERSION("0.1");

static dev_t _dev;
static struct cdev _cdev;
static struct class *_class;

static int  hello_open   (struct inode *inode, struct file *file);
static int  hello_release(struct inode *inode, struct file *file);
static long hello_ioctl  (struct file *file, unsigned int cmd, unsigned long arg);

static int  __init hello_init(void);
static void __exit hello_exit(void);

static const struct file_operations _fops = {
    .owner          = THIS_MODULE,
    .open           = hello_open,
    .release        = hello_release,
    .unlocked_ioctl = hello_ioctl,
};

module_init(hello_init);
module_exit(hello_exit);

static int current_id = STUDENT_ID;

static int hello_open(struct inode *inode, struct file *file) {
    pr_info("hello_kernel: device opened\n");
    return 0;
}

static int hello_release(struct inode *inode, struct file *file) {
    pr_info("hello_kernel: device closed\n");
    return 0;
}

static long hello_ioctl(struct file *file, unsigned int cmd, unsigned long arg) {
    int tmp_id;
    
    switch (cmd) {

    case IOCTL_PRINT: /* _IO: 단순한 명령 실행, 데이터 송수신 없이 커널에 메시지 출력 요청 */
        pr_info("hello_kernel: Hello, User! I'm %d\n", current_id);
        return 0;

    case IOCTL_GET_ID:   /* _IOR: 커널에서 사용자 공간으로 데이터 읽기 */
        if (copy_to_user((void __user *)arg, &current_id, sizeof(current_id))) {
            return -EFAULT; // 복사 실패 시 에러 반환
        }
        // 커널 로그에 ID 값 출력
        pr_info("hello_kernel: GET_ID -> %d\n", current_id);
        return 0; // 성공

    case IOCTL_SET_ID:   /* _IOW: 사용자 공간에서 커널로 데이터 쓰기 */
        if (copy_from_user(&tmp_id, (void __user *)arg, sizeof(tmp_id))) {
            return -EFAULT; // 복사 실패 시 에러 반환
        }
        pr_info("hello_kernel: SET_ID %d -> %d\n", current_id, tmp_id); // 커널 로그에 ID 변경 내용 출력
        current_id = tmp_id; // 현재 ID를 새로운 값으로 업데이트
        return 0; // 성공

    case IOCTL_EXCHANGE_MSG:   /* _IOWR: 양방향 데이터 교환 - 읽기/쓰기 모두 */
        struct hello_msg kernel_msg, user_msg;  // 커널과 사용자 간 데이터 교환을 위한 구조체 변수 선언
        
        // 1. 사용자로부터 구조체 데이터 읽어오기 (사용자 → 커널)
        if (copy_from_user(&user_msg, (void __user *)arg, sizeof(user_msg))) {
            return -EFAULT; // 데이터 읽기 실패 시 에러 반환
        }
        // 사용자로부터 받은 데이터를 커널 로그에 출력
        pr_info("hello_kernel: EXCHANGE_MSG received - id=%d, text=%s\n", user_msg.id, user_msg.text);

        // 2. 커널에서 응답 데이터 준비
        kernel_msg.id = current_id;  // 응답 ID를 현재 ID로 설정
        // 사용자가 보낸 메시지를 가공하여 응답 메시지 생성
        snprintf(kernel_msg.text, sizeof(kernel_msg.text), "Kernel processed: %s (original id: %d)", user_msg.text, user_msg.id);
        
        // 3. 현재 ID를 사용자가 보낸 새로운 ID로 업데이트
        current_id = user_msg.id;
        
        // 4. 처리된 데이터를 사용자에게 되돌려주기 (커널 → 사용자)
        if (copy_to_user((void __user *)arg, &kernel_msg, sizeof(kernel_msg))) {
            return -EFAULT; // 데이터 쓰기 실패 시 에러 반환
        }

        // 사용자에게 보낸 데이터를 커널 로그에 출력
        pr_info("hello_kernel: EXCHANGE_MSG sent - id=%d, text=%s\n", kernel_msg.id, kernel_msg.text);
        return 0; // 성공

        

    default:
        return -ENOTTY; // 지원하지 않는 ioctl
    }
}

static int __init hello_init(void) {
    int ret;

    /* 문자 디바이스 번호를 동적으로 할당 (주 번호, 부 번호) */
    ret = alloc_chrdev_region(&_dev, 0, 1, DEVICE_NAME);
    if (ret < 0) { // 디바이스 번호 할당 실패 시
        pr_err("hello_kernel: failed to alloc_chrdev_region\n"); // 에러 메시지 출력
        return ret;
    }

    /* 문자 디바이스 구조체 초기화 및 파일 연산 연결 */
    cdev_init(&_cdev, &_fops);
    _cdev.owner = THIS_MODULE; // 모듈 소유자 설정

    ret = cdev_add(&_cdev, _dev, 1);
    if (ret < 0) { // 디바이스 등록 실패 시
        pr_err("hello_kernel: failed to cdev_add\n"); // 에러 메시지 출력
        unregister_chrdev_region(_dev, 1); // 이전에 할당한 디바이스 번호 해제
        return ret;
    }

    /* 디바이스 클래스 생성 */
    _class = class_create(CLASS_NAME);
    if (IS_ERR(_class)) { // 클래스 생성 실패 시
        pr_err("hello_kernel: failed to create class\n"); // 에러 메시지 출력
        cdev_del(&_cdev); // 등록된 문자 디바이스 제거
        unregister_chrdev_region(_dev, 1); // 이전에 할당한 디바이스 번호 해제
        return PTR_ERR(_class); // 클래스 생성 실패 에러 코드 반환
    }

    /* /dev 디렉토리에 실제 디바이스 파일 생성 */
    device_create(_class, NULL, _dev, NULL, DEVICE_NAME);

    pr_info("hello_kernel: module loaded (major=%d, minor=%d)\n", MAJOR(_dev), MINOR(_dev)); // 모듈 로드 성공 메시지와 주/부 번호 출력
    return 0;
}

static void __exit hello_exit(void) {
    device_destroy(_class, _dev); // 디바이스 파일 제거
    class_destroy(_class);  // 클래스 제거
    cdev_del(&_cdev); // cdev 제거
    unregister_chrdev_region(_dev, 1);  // 디바이스 번호 해제

    pr_info("hello_kernel: module unloaded\n");
}
