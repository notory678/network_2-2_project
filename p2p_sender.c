// sender.c (파일 전송자)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <errno.h>
#include "packet_header.h"

#define PORT 9090
#define CHUNK_SIZE 4096

uint32_t calculate_crc32(const uint8_t *data, size_t length);

ssize_t write_n(int sock, const void *buf, size_t len) {
    size_t total = 0;
    while (total < len) {
        ssize_t n = write(sock, (const char *)buf + total, len - total);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (n == 0)
            return -1;
        total += n;
    }
    return total;
}

void send_file(int sock, const char *filepath) {
    FILE *fp = fopen(filepath, "rb");
    if (!fp) { perror("File open failed"); return; }

    // 1. 파일 크기 계산
    fseek(fp, 0, SEEK_END);
    uint64_t filesize = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    // 2. 파일 전체 CRC-32 계산
    uint8_t *file_mem = malloc(filesize);
    fread(file_mem, 1, filesize, fp);
    uint32_t total_crc = calculate_crc32(file_mem, filesize);
    free(file_mem);
    fseek(fp, 0, SEEK_SET);

    // 3. FileHeader 전송
    FileHeader fhead;
    fhead.magic = htonl(0x50325046);
    strncpy(fhead.filename, "sample_data.bin", 256);
    fhead.filesize = htobe64(filesize);
    fhead.total_chunks = htonl((filesize + CHUNK_SIZE - 1) / CHUNK_SIZE);
    fhead.file_crc32 = htonl(total_crc);
    write_n(sock, &fhead, sizeof(FileHeader));

    printf("[Sender] 파일 전송 시작: %s (크기: %lu bytes, CRC: 0x%08X)\n", 
           fhead.filename, filesize, total_crc);

    // 4. Chunk 단위 분할 전송 루프
    uint8_t buffer[CHUNK_SIZE];
    uint32_t chunk_id = 0;
    size_t bytes_read;

    while ((bytes_read = fread(buffer, 1, CHUNK_SIZE, fp)) > 0) {
        ChunkHeader chead;
        chead.chunk_id = htonl(chunk_id);
        chead.chunk_size = htonl((uint32_t)bytes_read);
        chead.chunk_crc32 = htonl(calculate_crc32(buffer, bytes_read));

        // 헤더 전송 + 데이터 본문 전송
        write_n(sock, &chead, sizeof(ChunkHeader));
        write_n(sock, buffer, bytes_read);

        chunk_id++;
        printf("\r전송 진행률: %u / %u 조각", chunk_id, ntohl(fhead.total_chunks));
        fflush(stdout);
    }
    printf("\n[Sender] 전송 완료!\n");
    fclose(fp);
}