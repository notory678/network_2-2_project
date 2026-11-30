// receiver.c (파일 수신자 및 무결성 검증)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include "packet_header.h"

#define CHUNK_SIZE 4096

uint32_t calculate_crc32(const uint8_t *data, size_t length);

// 지정한 바이트 수만큼 읽는 함수
int read_n(int sock, void *buf, size_t len) {
    size_t total = 0;
    while (total < len) {
        int n = read(sock, (char*)buf + total, len - total);
        if (n <= 0) return n;
        total += n;
    }
    return total;
}

void receive_file(int sock) {
    // 1. FileHeader 수신
    FileHeader fhead;
    if (read_n(sock, &fhead, sizeof(FileHeader)) <= 0) return;

    uint64_t filesize = be64toh(fhead.filesize);
    uint32_t total_chunks = ntohl(fhead.total_chunks);
    uint32_t expected_crc = ntohl(fhead.file_crc32);

    printf("[Receiver] 파일 수신 시작: %s (크기: %lu bytes, 예상 CRC: 0x%08X)\n", 
           fhead.filename, filesize, expected_crc);

    char save_path[512];
    snprintf(save_path, sizeof(save_path), "received_%s", fhead.filename);
    FILE *fp = fopen(save_path, "wb");

    // 2. 조각 수신 및 검증 루프
    uint8_t buffer[CHUNK_SIZE];
    for (uint32_t i = 0; i < total_chunks; i++) {
        ChunkHeader chead;
        read_n(sock, &chead, sizeof(ChunkHeader));
        uint32_t c_size = ntohl(chead.chunk_size);
        uint32_t c_crc = ntohl(chead.chunk_crc32);

        read_n(sock, buffer, c_size);

        // 조각별 CRC-32 검증
        if (calculate_crc32(buffer, c_size) != c_crc) {
            printf("\n[Error] 조각 #%u 무결성 검증 실패 (패킷 손상)!\n", i);
            fclose(fp);
            return;
        }

        fwrite(buffer, 1, c_size, fp);
    }
    fclose(fp);

    // 3. 최종 전체 파일 무결성 검증
    FILE *verify_fp = fopen(save_path, "rb");
    uint8_t *full_mem = malloc(filesize);
    fread(full_mem, 1, filesize, verify_fp);
    uint32_t actual_crc = calculate_crc32(full_mem, filesize);
    free(full_mem);
    fclose(verify_fp);

    printf("\n----------------------------------------\n");
    printf("원본 파일 CRC: 0x%08X\n", expected_crc);
    printf("수신 파일 CRC: 0x%08X\n", actual_crc);
    if (expected_crc == actual_crc) {
        printf("🎉 [성공] 파일 무결성 100%% 일치! (정상 전송 완료)\n");
    } else {
        printf("❌ [경고] 무결성 불일치! 파일이 변조/손상되었습니다.\n");
    }
    printf("----------------------------------------\n");
}