#include <stdio.h>
#include <stdint.h>

int main(void){

    FILE* fp = fopen("2-ibm-logo.ch8","rb");
    if (fp == NULL){
        printf("Dosya acilamadi!");
        return 1;
    }

    fseek(fp,0,SEEK_END);
    long size = ftell(fp);
    if( size < 0){
        printf("Dosya okunamadi!\n");
        fclose(fp);
        return 4;
    }
    rewind(fp);

    if (size > 3584){
        printf("ROM bellege sigmiyor!\n");
        fclose(fp);
        return 2;
    }

    unsigned char memory[4096] = {0};
    size_t pc = 0x200;

    size_t okunan = fread(memory + pc, 1, (size_t)size, fp);
    if (okunan != (size_t)size){
        printf("Dosya tam okunamadi!\n");
        fclose(fp);
        return 3;
    }

    for(size_t i=0;i< (okunan / 2); i++){
        printf("\n%04zX: ",pc);
        // tam olarak 16 bit olmasi icin
        uint16_t opcode = (memory[pc] << 8 ) | memory[pc+1]; //big endian

        uint8_t first = (opcode & 0xF000) >> 12;
        uint8_t reg1 = (opcode & 0x0F00) >> 8;
        uint8_t reg2 = (opcode & 0x00F0) >> 4;
        uint8_t last = opcode & 0x000F;//bunlara gerekmiyo cunku saga dayali zaten 0-15 araliginda mesela bu 
        uint16_t last2 = opcode & 0x00FF;
        uint16_t last3 = opcode & 0x0FFF;

        printf("first:%01X reg1:%01X reg2:%01X last:%01X last2:%02X last3:%03X ",first,reg1,reg2,last,last2,last3);
        pc+=2; // instructionlar 2bayt
    }
    
    printf("\n");
    fclose(fp);
    return 0;
    
}