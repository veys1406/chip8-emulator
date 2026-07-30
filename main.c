#include <stdio.h>
#include <string.h>
#include <stdint.h>

int main(int argc, char **argv){

    if (argc < 2) {
        printf("Kullanim: ./chip8.exe 'rom'\n");
        return 1;
    }

    FILE* fp = fopen(argv[1],"rb");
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
    // bunlar componentlar
    unsigned char memory[4096] = {0};
    size_t pc = 0x200;
    unsigned char registers[16] = {0};
    uint16_t index_reg = 0;
    unsigned char display[64*32] = {0}; // her pixel 1 byte
    uint16_t stack[16] = {0};
    unsigned char stackPointer = 0;


    size_t okunan = fread(memory + pc, 1, (size_t)size, fp);
    if (okunan != (size_t)size){
        printf("Dosya tam okunamadi!\n");
        fclose(fp);
        return 3;
    }

    int counter = 0;

    while(1){
        if(counter == 10000){
            printf("\nMax komut sayisina ulasildi!\n");
            break;
        }
        printf("\n%04zX: ",pc);
        // tam olarak 16 bit olmasi icin
        uint16_t opcode = (memory[pc] << 8 ) | memory[pc+1]; //big endian

        uint8_t first = (opcode & 0xF000) >> 12;
        uint8_t reg1 = (opcode & 0x0F00) >> 8;
        uint8_t reg2 = (opcode & 0x00F0) >> 4;
        uint8_t last = opcode & 0x000F;//bunlara gerekmiyo cunku saga dayali zaten 0-15 araliginda mesela bu 
        uint8_t last2 = opcode & 0x00FF;
        uint16_t last3 = opcode & 0x0FFF;

        pc+=2; // instructionlar 2bayt
        // FETCH PC+2 EXECUTE

        switch (first){

            case 0x0: 
                switch (last2){
                case 0xE0: memset(display, 0, sizeof(display)); break;
                case 0xEE: 
                    if(stackPointer == 0){
                        printf("Stack boş!");
                    }else{
                        pc= stack[stackPointer-1];
                        stackPointer--;
                    }
                break;
                default: break;
                }
            break;

            case 0x8:
                switch (last){
                case 0x0: registers[reg1] = registers[reg2]; break;
                case 0x1: registers[reg1] |= registers[reg2]; registers[15] = 0; break;
                case 0x2: registers[reg1] &= registers[reg2]; registers[15] = 0; break;
                case 0x3: registers[reg1] ^= registers[reg2]; registers[15] = 0; break;
                case 0x4: {
                    int sum = registers[reg1] + registers[reg2];
                    registers[reg1] = sum;
                    if(sum>255) registers[15] = 1;
                    else registers[15] = 0;
                }break;
                case 0x5:{
                    unsigned char vX = registers[reg1];
                    unsigned char vY = registers[reg2];
                    registers[reg1] -= registers[reg2];
                    if(vX >= vY) registers[15] = 1;
                    else registers[15] = 0;
                }break;
                case 0x6:{ // y ignore 
                    unsigned char temp = registers[reg1];
                    registers[reg1] >>= 1;
                    if((temp & 1) == 1) registers[15] = 1;
                    else registers[15] = 0;
                }break;
                case 0x7:{
                    unsigned char vX = registers[reg1];
                    unsigned char vY = registers[reg2];
                    registers[reg1] = vY - vX;
                    if(vY >= vX) registers[15] = 1;
                    else registers[15] = 0;
                } break;
                case 0xE:{ // y ignore 
                    unsigned char temp = registers[reg1];
                    registers[reg1] <<= 1;
                    if((temp >> 7) == 1) registers[15] = 1;
                    else registers[15] = 0;
                }break;
                default: break;
                }
            break;

            case 0xE: 
                switch (last2){
                case 0x9E:
                    
                break;

                case 0xA1:
                    
                break;
                default: break;
                }
            break;

            case 0xF: 
                switch (last2){
                case 0x07: break;
                case 0x0A: break;
                case 0x15: break;
                case 0x18: break;
                case 0x1E: break;
                case 0x29: break;
                case 0x33: break;
                case 0x55: break;
                case 0x65: break;

                default: break;
                }
            break;

            case 0x1: pc = last3; break;

            case 0x2:
                if(stackPointer >= 16){
                    printf("Stack dolu!");
                }else{
                    stack[stackPointer] = pc;
                    pc=last3;
                    stackPointer++;
                }
            break;

            case 0x3:
                if (registers[reg1] == last2) pc+=2;
            break;

            case 0x4:
                if (registers[reg1] != last2) pc+=2;
            break;
                
            case 0x5:
                if(registers[reg1] == registers[reg2]) pc+=2;
            break;

            case 0x6: registers[reg1] = last2; break;

            case 0x7: registers[reg1] = registers[reg1] + last2; break;

            case 0x9:
                if(registers[reg1] != registers[reg2]) pc+=2;
            break;

            case 0xA: index_reg = last3; break;

            case 0xB: pc = last3 + registers[0];  break;

            case 0xC: break;

            case 0xD:
                registers[15] = 0;
                unsigned char reg1value = registers[reg1] % 64;
                unsigned char reg2value = registers[reg2] % 32;
                for(int satir=0; satir<last; satir++){
                    if((reg2value+satir) > 31) break;
                    for(int sutun=0; sutun<8; sutun++){
                        if((reg1value+sutun) > 63) break;// tasma olursa
                        uint8_t displaybit= display[(reg2value+satir)*64 + (reg1value+sutun)];
                        uint8_t spritebit= ((memory[index_reg + satir] >> (7-sutun)) & 1);
                        if((displaybit & spritebit) == 1) registers[15] = 1;
                        display[(reg2value+satir)*64 + (reg1value+sutun)] ^= spritebit;
                    }
                }

            break;

            default: break;
        }

        printf(" %04X  I=%03X  V0=%02X  V1=%02X",opcode,index_reg,registers[0],registers[1]);
        counter++;
    }
    for (int i=0; i<2048 ; i++){
        if(i%64==0) printf("\n");
        if(display[i] == 1) printf("##");
        else printf("  ");
    }
    printf("\n");
    fclose(fp);
    return 0;
    
}