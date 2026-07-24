#include <stdio.h>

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
    size_t index = 0x200;

    size_t okunan = fread(memory + index, 1, (size_t)size, fp);
    if (okunan != (size_t)size){
        printf("Dosya tam okunamadi!\n");
        fclose(fp);
        return 3;
    }
    for(size_t i=0;i<okunan;i++){
        if(i%16 ==0){
            printf("\n%04zX: ",index+i);
        }
        printf("%02X ",memory[index+i]);
    }
    printf("\n");
    fclose(fp);
    return 0;
    
}