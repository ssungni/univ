#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

#include "../include/abi.h"

static void usage(const char *prog) {
    fprintf(stderr,
        "Usage:\n"
        "  %s print                    # _IO   : 커널에 Hello 메시지 요청\n"
        "  %s get                      # _IOR  : 커널에서 id 읽기\n"
        "  %s set <id>                 # _IOW  : 커널의 id 설정\n"
        "  %s exchange <id> <message>  # _IOWR : 구조체 기반 데이터 교환\n",
        prog, prog, prog, prog);
}

static int open_device(void) {
    int fd = open(DEVICE_PATH, O_RDWR);
    if (fd < 0) {
        perror("open");
        fprintf(stderr,
                "hint: 커널 모듈이 로드되어 있고 %s 이 존재하는지 확인하세요.\n",
                DEVICE_PATH);
    }
    return fd;
}

/* 메인 함수 */
int main(int argc, char *argv[]) {
    int fd; // 파일 디스크립터
    int id; // ID 값을 저장할 변수

    /* 명령행 인수가 2개 미만이면 사용법 출력 후 종료 */
    if (argc < 2) { 
        usage(argv[0]); 
        return EXIT_FAILURE; 
    }

    /* 디바이스 파일 열기 */
    fd = open_device();
    if (fd < 0) return EXIT_FAILURE; // 파일 열기 실패 시 프로그램 종료

    /* 첫 번째 인수에 따라 명령 분기 */
    if (strcmp(argv[1], "print") == 0) {
        if (ioctl(fd, IOCTL_PRINT) < 0) { // 호출 실패 시 에러 처리
            perror("ioctl PRINT");
            close(fd);
            return EXIT_FAILURE;
        }
        printf("[_IO] HELLO_IOCTL_PRINT 호출 완료. dmesg에서 로그를 확인하세요.\n"); // 성공 메시지 출력

    } else if (strcmp(argv[1], "get") == 0) { // IOCTL_GET_ID 호출 (커널에서 데이터 읽기)
        if (ioctl(fd, IOCTL_GET_ID, &id) < 0) { // 호출 실패 시 에러 처리
            perror("ioctl GET_ID");
            close(fd);
            return EXIT_FAILURE;
        }
        printf("[_IOR] HELLO_IOCTL_GET_ID: id = %d\n", id); // 커널에서 읽은 ID 값 출력

    } else if (strcmp(argv[1], "set") == 0) {  // set 명령은 id 인수가 필요함
        if (argc != 3) {
            fprintf(stderr, "Error: set command requires an id argument\n");
            usage(argv[0]);
            close(fd);
            return EXIT_FAILURE;
        }
        
        // IOCTL_SET_ID 호출 (커널로 데이터 쓰기)
        id = atoi(argv[2]);
        if (ioctl(fd, IOCTL_SET_ID, &id) < 0) {
            perror("ioctl SET_ID");
            close(fd);
            return EXIT_FAILURE;
        }
        printf("[_IOW] HELLO_IOCTL_SET_ID: id -> %d 로 설정 요청 완료.\n", id); // 설정 완료 메시지 출력

    } else if (strcmp(argv[1], "exchange") == 0) { // exchange 명령은 id와 message 인수가 필요함
        if (argc != 4) {
            fprintf(stderr, "Error: exchange command requires id and message arguments\n");
            usage(argv[0]);
            close(fd);
            return EXIT_FAILURE;
        }
        
        // IOCTL_EXCHANGE_MSG 호출 (구조체 기반 데이터 교환)
        struct hello_msg msg;
        msg.id = atoi(argv[2]);
        /* 메시지 복사 (버퍼 오버플로우 방지) */
        strncpy(msg.text, argv[3], sizeof(msg.text) - 1);
        msg.text[sizeof(msg.text) - 1] = '\0';

        /* 보내는 데이터 출력 */
        printf("보내는 데이터: id=%d, text='%s'\n", msg.id, msg.text);
        
        /* ioctl 호출로 구조체 데이터 교환 */
        if (ioctl(fd, IOCTL_EXCHANGE_MSG, &msg) < 0) {
            perror("ioctl EXCHANGE_MSG");
            close(fd);
            return EXIT_FAILURE;
        }
        
        /* 교환 결과 출력 */
        printf("[_IOWR] HELLO_IOCTL_EXCHANGE_MSG 결과:\n");
        printf("  받은 ID: %d\n", msg.id);
        printf("  받은 메시지: %s\n", msg.text);

    } else { // 알 수 없는 명령어인 경우 사용법 출력
        usage(argv[0]);
        close(fd);
        return EXIT_FAILURE;
    }

    close(fd); // 디바이스 파일 닫기
    return EXIT_SUCCESS; // 프로그램 성공 종료
}