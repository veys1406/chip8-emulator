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

        printf("%04X ",opcode);
        pc+=2; // instructionlar 2bayt
    }
    
    printf("\n");
    fclose(fp);
    return 0;
    
}