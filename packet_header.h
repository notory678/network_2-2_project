#pragma pack(push, 1) // 패딩 바이트 제거 (네트워크 전송용)

// 메시지 종류
typedef enum {
    FILE_REQ = 1,
    FILE_HEADER = 2,
    CHUNK = 3,
    HEARTBEAT = 4,
    DONE = 5,
    ERROR = 6
} MessageType;

// 공통 헤더 
typedef struct {
    uint32_t magic;         // 프로토콜 식별자 (0x50325046 -> 'P2PF')
    uint8_t version;        // 프로토콜 버전
    uint8_t message_type;   // 메시지 유형 
    uint16_t reserved;      // 예약 필드 (향후 확장용)
    uint32_t length;        // payload 길이
} CommonHeader;

// 최초 파일 정보 헤더 
typedef struct {
    uint64_t filesize;      // 파일 총 바이트 수 
    uint32_t total_chunks;  // 총 조각 개수
    uint32_t file_crc32;    // 파일 전체의 CRC-32 체크섬 값
} FileHeader;

// 조각별 전송 헤더 
typedef struct {
    uint32_t chunk_id;      // 현재 조각 번호
    uint32_t chunk_size;    // 이번 조각의 실제 데이터 바이트 수 (최대 4096B)
    uint32_t chunk_crc32;   // 이 조각만의 CRC-32 체크섬 (전송 중 손상 감지)
} ChunkHeader;

// 파일 요청 메시지
typedef struct {
    char filename[256];
    uint64_t start_offset;
} FileRequest;

// 하트비트 메시지
typedef struct {
    uint64_t received_offset;
} Heartbeat;

// 오류 메시지
typedef struct {
    uint32_t error_code;
} ErrorPayload;

#pragma pack(pop)