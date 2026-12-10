
#include <stdint.h>

/* ============================================================================
 * BÖLÜM 1: BÝT ÝÞLEMLERÝ FONKSÝYONLARI
 * ============================================================================ */
uint8_t bit_set(uint8_t reg, uint8_t bit) {
    return reg | (uint8_t)(1U << bit);
}

uint8_t bit_clear(uint8_t reg, uint8_t bit) {
    return reg & (uint8_t)(~(1U << bit));
}

uint8_t bit_toggle(uint8_t reg, uint8_t bit) {
    return reg ^ (uint8_t)(1U << bit);
}

uint8_t bit_read(uint8_t reg, uint8_t bit) {
    return (reg >> bit) & 1U;
}

void print_binary(uint8_t val) {
    int i;
    printf("0b");
    for (i = 7; i >= 0; i--) {
        printf("%u", (val >> i) & 1U);
        if (i == 4) printf("_");
    }
    printf(" (0x%02X)\n", val);
}

/* ============================================================================
 * BÖLÜM 2: MSB / LSB BÝRLEÞTÝRME VE BMP280 BASINÇ OKUMA
 * ============================================================================ */
uint16_t combine_16bit(uint8_t msb, uint8_t lsb) {
    return (uint16_t)(((uint16_t)msb << 8) | (uint16_t)lsb);
}

/* BMP280: 0xF7 (press_msb [19:12]), 0xF8 (press_lsb [11:4]), 0xF9 (press_xlsb [7:4]) */
uint32_t bmp280_combine_pressure(uint8_t press_msb, uint8_t press_lsb, uint8_t press_xlsb) {
    return ((uint32_t)press_msb << 12) |
           ((uint32_t)press_lsb << 4)  |
           ((uint32_t)press_xlsb >> 4);
}

/* ============================================================================
 * BÖLÜM 4: STATIC ÇAÐRI SAYACI
 * ============================================================================ */
void call_counter_demo(void) {
    static uint32_t call_count = 0;
    call_count++;
    printf("Fonksiyon cagrildi. Toplam cagri sayisi: %u\n", call_count);
}

/* ============================================================================
 * BÖLÜM 5: TELEMETRÝ PAKETLEME (PACK) VE ÇÖZME (UNPACK)
 * ============================================================================ */
#define TELEMETRY_PACKET_SIZE 9

void pack_telemetry(uint8_t *buffer, uint32_t time_ms, int32_t altitude_cm, uint8_t status_flags) {
    /* Zaman (uint32_t -> 4 bayt, Little Endian) */
    buffer[0] = (uint8_t)(time_ms & 0xFFU);
    buffer[1] = (uint8_t)((time_ms >> 8) & 0xFFU);
    buffer[2] = (uint8_t)((time_ms >> 16) & 0xFFU);
    buffer[3] = (uint8_t)((time_ms >> 24) & 0xFFU);

    /* Irtifa (int32_t -> 4 bayt, Little Endian) */
    uint32_t alt_raw = (uint32_t)altitude_cm;
    buffer[4] = (uint8_t)(alt_raw & 0xFFU);
    buffer[5] = (uint8_t)((alt_raw >> 8) & 0xFFU);
    buffer[6] = (uint8_t)((alt_raw >> 16) & 0xFFU);
    buffer[7] = (uint8_t)((alt_raw >> 24) & 0xFFU);

    /* Durum Bayraklari (uint8_t -> 1 bayt) */
    buffer[8] = status_flags;
}

void unpack_telemetry(const uint8_t *buffer, uint32_t *time_ms, int32_t *altitude_cm, uint8_t *status_flags) {
    *time_ms = ((uint32_t)buffer[0])       |
               ((uint32_t)buffer[1] << 8)  |
               ((uint32_t)buffer[2] << 16) |
               ((uint32_t)buffer[3] << 24);

    uint32_t alt_raw = ((uint32_t)buffer[4])       |
                       ((uint32_t)buffer[5] << 8)  |
                       ((uint32_t)buffer[6] << 16) |
                       ((uint32_t)buffer[7] << 24);
    *altitude_cm = (int32_t)alt_raw;

    *status_flags = buffer[8];
}

int main(void) {
    int i;

    /* --- BÖLÜM 1 TEST --- */
    printf("=== BOLUM 1: BIT ISLEMLERI ===\n");
    uint8_t reg = 0x00;
    printf("Baslangic     : "); print_binary(reg);

    reg = bit_set(reg, 3);
    printf("Bit 3 Set     : "); print_binary(reg);

    reg = bit_set(reg, 6);
    printf("Bit 6 Set     : "); print_binary(reg);

    printf("Bit 3 Oku     : %u\n", bit_read(reg, 3));

    reg = bit_toggle(reg, 3);
    printf("Bit 3 Toggle  : "); print_binary(reg);

    reg = bit_clear(reg, 6);
    printf("Bit 6 Clear   : "); print_binary(reg);

    /* --- BÖLÜM 2 TEST --- */
    printf("\n=== BOLUM 2: MSB VE LSB ===\n");
    uint16_t val1 = combine_16bit(0x12, 0x34);
    printf("MSB=0x12, LSB=0x34 -> 0x%04X (%u)\n", val1, val1);

    uint16_t val2_u = combine_16bit(0xFF, 0x38);
    int16_t  val2_s = (int16_t)val2_u;
    printf("MSB=0xFF, LSB=0x38 -> uint16_t: %u | int16_t: %d\n", val2_u, val2_s);

    /* BMP280 Ornek Ham Basinc Register Degerleri */
    uint8_t p_msb = 0x55, p_lsb = 0x66, p_xlsb = 0x70;
    uint32_t raw_pressure = bmp280_combine_pressure(p_msb, p_lsb, p_xlsb);
    printf("BMP280 Ham Basinc (20-bit): 0x%05X (%u)\n", raw_pressure, raw_pressure);

    /* --- BÖLÜM 3 TEST --- */
    printf("\n=== BOLUM 3: ENDIANNESS ===\n");
    uint32_t endian_test = 0x12345678;
    uint8_t *byte_ptr = (uint8_t *)&endian_test;
    printf("0x12345678 bellek dizilimi (dusuk adresten yuksege): ");
    for (i = 0; i < 4; i++) {
        printf("0x%02X ", byte_ptr[i]);
    }
    printf("\nSonuc: Ilk adreste 0x%02X bulundugu icin sistem %s.\n",
           byte_ptr[0], (byte_ptr[0] == 0x78) ? "LITTLE ENDIAN" : "BIG ENDIAN");

    /* --- BÖLÜM 4 TEST --- */
    printf("\n=== BOLUM 4: STATIC VE CONST ===\n");
    call_counter_demo();
    call_counter_demo();
    call_counter_demo();

    /* CONST HATA TESTI AKTIF */
#if 1
    const uint16_t max_altitude = 3000;
    max_altitude = 3500; /* HATA: assignment of read-only variable 'max_altitude' */
#endif

    /* --- BÖLÜM 5 TEST --- */
    printf("\n=== BOLUM 5: TELEMETRI PAKETI ===\n");
    uint8_t flight_status = 0x00;

    flight_status = bit_set(flight_status, 0);
    printf("1. Kalkis algilandi           : "); print_binary(flight_status);

    flight_status = bit_set(flight_status, 1);
    printf("2. Tepe noktasi algilandi     : "); print_binary(flight_status);

    flight_status = bit_set(flight_status, 2);
    printf("3. Suruklenme parasutu acildi : "); print_binary(flight_status);

    flight_status = bit_set(flight_status, 3);
    printf("4. Ana parasut acildi         : "); print_binary(flight_status);

    uint32_t tx_time = 125430;
    int32_t  tx_alt  = 284550;
    uint8_t  packet[TELEMETRY_PACKET_SIZE];

    pack_telemetry(packet, tx_time, tx_alt, flight_status);

    printf("\nOlusturulan Paket (%d bayt): ", TELEMETRY_PACKET_SIZE);
    for (i = 0; i < TELEMETRY_PACKET_SIZE; i++) {
        printf("%02X ", packet[i]);
    }
    printf("\n");

    uint32_t rx_time = 0;
    int32_t  rx_alt  = 0;
    uint8_t  rx_status = 0;

    unpack_telemetry(packet, &rx_time, &rx_alt, &rx_status);
    printf("Cozulen Degerler -> Zaman: %u ms | Irtifa: %d cm | Durum: 0x%02X\n",
           rx_time, rx_alt, rx_status);

    return 0;
}
