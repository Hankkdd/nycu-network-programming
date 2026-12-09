# NYCU 網路程式設計概論 上機作業

陽明交大「網路程式設計概論」的上機作業程式，以及自己出的模擬練習題。程式都建立在課本 *UNIX Network Programming, Vol. 1 (3rd ed.)* 的範例程式 `unpv13e` 上。

學號已換成 `000000000`。

## 作業

| 作業 | 檔案 | 內容 | 用到的章節 |
|---|---|---|---|
| A1 | `A1/hw1cli.c` | TCP client，收兩個數字、算 hash 回傳 | Ch5 |
| A2 | `A2/hw2cli.c` | 用 `select` 同時處理鍵盤輸入和 socket，逐鍵送出並處理訊息黏包 | Ch5、Ch6 |
| A3 | `A3/hw3cli.c` | 用 `gethostbyname` 查 IP 回答 server，處理 TCP 訊息黏在一起的情況 | Ch11 |
| A4 | `A4/ass4cli26.c` | UDP client 兼 concurrent TCP server：`fork` 處理每條連線，用 exit code 把數字傳回 parent 加總 | Ch5、Ch8 |
| A6 | `A6/ass6serv26.c` | 最多 10 人的聊天室 server：單一 process 用 `select` 管所有連線，處理動態加入、Ctrl+D／Ctrl+C 離開、滿員時暫停 accept | Ch6、Ch7 |

## 模擬練習

`practice/` 是考前自己準備的模擬題（不是老師公布的題目），每題配一個模擬 server：

| 題目 | 模擬 server | 練習重點 |
|---|---|---|
| `practice3.html` | `mock3serv.c` | `gethostbyname`、`gethostbyaddr`、`getservbyname` |
| `practice4.html` | `mock4serv.c` | UDP 遺失重送（`select` timeout）、假 datagram 過濾 |
| `practice5.html` | `mock5serv.c` | `getsockopt`、`SO_RCVTIMEO`、`shutdown`、`SO_LINGER` |

`a3serv.c` 用來重現 A3 的訊息黏包問題。

## 編譯

把檔案放進 `unpv13e/tcpcliserv`（UDP 相關的放 `unpv13e/udpcliserv`），在該目錄執行：

```bash
gcc -I../lib -g -O2 -D_REENTRANT -Wall hw3cli.c -o hw3cli ../libunp.a -lpthread
```

執行時給 server 的 IP：

```bash
./hw3cli 127.0.0.1
```
