# MiniBinder – README

이 리포지토리는  **MiniBinder 과제**용 코드입니다.  
이 문서는 **빌드**, **커널 모듈 로드/언로드**, **서버/클라이언트 실행 방법**만 간단히 정리합니다.

> 커널 모듈 실습은 반드시 **VM(연습용 리눅스 환경)** 에서 하는 것을 권장합니다.  

---

## 1. 디렉토리 구조 (요약)

프로젝트 루트 기준 대략 다음과 같이 구성되어 있습니다.

```text
.
├── Makefile
├── binder
│   ├── kernel/   # 커널 모듈 소스 (core.c 등)
│   └── lib/      # 유저 공간 라이브러리 (binder.c, parcel.c, looper.c, *.h)
└── apps
    ├── client.c  # 클라이언트 예제
    └── server.c  # 서버 예제
```

빌드 결과물은 모두 `./.build/` 아래에 생성됩니다.

---

## 2. 빌드

프로젝트 루트 디렉토리에서:

```bash
make
```

명령을 실행하면, 다음과 같이 프로그램이 생성됩니다. 

- 커널 모듈: `./.build/minibinder.ko`
- 서버 프로그램: `./.build/server`
- 클라이언트 프로그램: `./.build/client`


---

## 3. 커널 모듈 로드

먼저 커널에 MiniBinder 모듈을 올립니다.

```bash
sudo insmod .build/minibinder.ko
```

로드 성공 여부는:

```bash
sudo dmesg | tail
```

에서 `minibinder: module loaded` 와 비슷한 메시지가 보이는지 확인하세요.

---

## 4. 디바이스 노드 확인

MiniBinder 모듈은 `/dev/minibinder` 캐릭터 디바이스를 생성합니다.

```bash
ls -l /dev/minibinder
```

예시:

```text
crw-rw---- 1 root root <major> <minor> /dev/minibinder
```

이와 비슷한 출력이 보이면 정상입니다.

---

## 5. 서버 실행 (터미널 #1)

> **중요:** 서버와 클라이언트는 서로 다른 터미널에서 실행하는 것을 권장합니다.  

### 5-1. 터미널 #1에서 서버 실행

프로젝트 루트에서:

```bash
sudo ./.build/server
```


서버는 계속 켜둔 상태에서, **다른 터미널**에서 클라이언트를 실행하도록 하세요.

---

## 6. 클라이언트 실행 (터미널 #2)

이제 새로운 터미널을 하나 더 열고, 동일한 프로젝트 루트로 이동한 뒤:

```bash
sudo ./.build/client
```

클라이언트는 내부에서:

1. `/dev/minibinder`에 attach
2. 시스템 바인더에 `"caculate_service"`를 BIND 요청
3. 얻은 binder를 통해 `TRANSACTION_ADD`, `SUB`, `MUL` 등의 RPC를 전송
4. 서버에서 계산한 결과를 받아 출력

하는 흐름으로 동작합니다.


---

## 7. 커널 로그 확인

서버/클라이언트를 한 번씩 실행하고 나서, 커널 로그를 확인하는 것을 권장합니다. 

```bash
sudo dmesg | tail
```

예상되는 메시지 예시:

- `minibinder: ATTACH -> handle=1`
- `SEND: handle=... code=...`
- `RECV: handle=... code=... offset=...`


---

## 8. 서버/클라이언트 종료

- 터미널에서 `Ctrl + C` 명령으로 서버 및 클라이언트를 종료할 수 있습니다.

> 서버가 켜져있지 않은 상태에서 클라이언트를 실행하면  
> 트랜잭션이 제대로 처리되지 않거나 블록될 수 있습니다.

---

## 9. 커널 모듈 언로드

실습이 끝났다면 커널에서 모듈을 제거합니다.

```bash
sudo rmmod minibinder
sudo dmesg | tail
```

- `minibinder: module unloaded` 비슷한 메시지가 나오는지 확인합니다.
- `/dev/minibinder` 노드도 사라져야 정상입니다.

```bash
ls -l /dev/minibinder
# → No such file or directory (이면 정상)
```

> 만약 `rmmod: ERROR: Module minibinder is in use` 가 뜨면,  
> 서버/클라이언트 프로세스가 아직 살아 있는지 확인하고 모두 종료한 뒤 다시 시도하세요.

---

## 10. 빌드 산출물 정리

빌드 산출물을 모두 지우고 싶다면:

```bash
make clean
```

- `.build/` 디렉토리 및 중간 산출물이 삭제됩니다.

> 이미 커널에 올라가 있는 모듈은 `make clean`으로 지워지지 않으므로,  
> 먼저 `sudo rmmod minibinder`로 모듈을 내린 뒤 `make clean`을 실행하세요.
