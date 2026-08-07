#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include <stdbool.h>
#include <SDL2/SDL.h>

int main(int argc, char **argv){
    srand(time(NULL));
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

    if(SDL_Init(SDL_INIT_VIDEO) != 0 ){
        printf("SDL baslatilamadi!"); return 8;
    }
    SDL_Window *window = SDL_CreateWindow("CHIP-8",SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,640, 320, SDL_WINDOW_SHOWN);
    if(window == NULL) {printf("%s", SDL_GetError()); return 7;}
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if(renderer == NULL) {printf("%s", SDL_GetError()); return 7;}
    SDL_RenderSetScale(renderer, 10, 10);

    // bunlar componentlar
    unsigned char memory[4096] = {0};
    size_t pc = 0x200;
    unsigned char registers[16] = {0};
    uint16_t index_reg = 0;
    unsigned char display[64*32] = {0}; // her pixel 1 byte
    uint16_t stack[16] = {0};
    unsigned char stackPointer = 0;
    unsigned char delayTimer = 0;
    unsigned char soundTimer = 0;
    unsigned char keypad[16] = {0};

    size_t okunan = fread(memory + pc, 1, (size_t)size, fp);
    if (okunan != (size_t)size){
        printf("Dosya tam okunamadi!\n");
        fclose(fp);
        return 3;
    }

    unsigned char font[80] = {
        0xF0,0x90,0x90,0x90,0xF0, //0
        0x20,0x60,0x20,0x20,0x70, //1
        0xF0,0x10,0xF0,0x80,0xF0, //2
        0xF0,0x10,0xF0,0x10,0xF0, //3
        0x90,0x90,0xF0,0x10,0x10, //4
        0xF0,0x80,0xF0,0x10,0xF0, //5
        0xF0,0x80,0xF0,0x90,0xF0, //6
        0xF0,0x10,0x20,0x40,0x40, //7
        0xF0,0x90,0xF0,0x90,0xF0, //8
        0xF0,0x90,0xF0,0x10,0xF0, //9
        0xF0,0x90,0xF0,0x90,0x90, //A
        0xE0,0x90,0xE0,0x90,0xE0, //B
        0xF0,0x80,0x80,0x80,0xF0, //C
        0xE0,0x90,0x90,0x90,0xE0, //D
        0xF0,0x80,0xF0,0x80,0xF0, //E
        0xF0,0x80,0xF0,0x80,0x80, //F
    };
    memcpy(memory+0x50, font, sizeof(font));

    // rom yukleme
    double total =0;
    Uint32 son_zaman = SDL_GetTicks();
    bool calisiyor = true;
    while(calisiyor){
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if(e.type == SDL_QUIT) calisiyor = false;
            if(e.type == SDL_KEYDOWN){
                switch (e.key.keysym.sym){
                case SDLK_x: keypad[0] = 1; break;
                case SDLK_1: keypad[1] = 1; break;
                case SDLK_2: keypad[2] = 1; break;
                case SDLK_3: keypad[3] = 1; break;
                case SDLK_q: keypad[4] = 1; break;
                case SDLK_w: keypad[5] = 1; break;
                case SDLK_e: keypad[6] = 1; break;
                case SDLK_a: keypad[7] = 1; break;
                case SDLK_s: keypad[8] = 1; break;
                case SDLK_d: keypad[9] = 1; break;
                case SDLK_z: keypad[10] = 1; break;
                case SDLK_c: keypad[11] = 1; break;
                case SDLK_4: keypad[12] = 1; break;
                case SDLK_r: keypad[13] = 1; break;
                case SDLK_f: keypad[14] = 1; break;
                case SDLK_v: keypad[15] = 1; break;
                case SDLK_ESCAPE: calisiyor = false; break;
                default:
                    break;
                }
            }
            if(e.type == SDL_KEYUP){
                switch (e.key.keysym.sym){
                case SDLK_x: keypad[0] = 0; break;
                case SDLK_1: keypad[1] = 0; break;
                case SDLK_2: keypad[2] = 0; break;
                case SDLK_3: keypad[3] = 0; break;
                case SDLK_q: keypad[4] = 0; break;
                case SDLK_w: keypad[5] = 0; break;
                case SDLK_e: keypad[6] = 0; break;
                case SDLK_a: keypad[7] = 0; break;
                case SDLK_s: keypad[8] = 0; break;
                case SDLK_d: keypad[9] = 0; break;
                case SDLK_z: keypad[10] = 0; break;
                case SDLK_c: keypad[11] = 0; break;
                case SDLK_4: keypad[12] = 0; break;
                case SDLK_r: keypad[13] = 0; break;
                case SDLK_f: keypad[14] = 0; break;
                case SDLK_v: keypad[15] = 0; break;
                default:
                    break;
                }
            }
        }       
        Uint32 simdi = SDL_GetTicks();
        total += simdi - son_zaman;
        son_zaman = simdi;
        while(total >= 16.67){
            if(delayTimer != 0) delayTimer--;
            if(soundTimer != 0) soundTimer--;
            total -= 16.67;

            for(int i=0;i<12;i++){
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
                        case 0x6:{
                            unsigned char temp = registers[reg2];
                            registers[reg1] = registers[reg2] >> 1;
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
                        case 0xE:{
                            unsigned char temp = registers[reg2];
                            registers[reg1] = registers[reg2] << 1;
                            if((temp >> 7) == 1) registers[15] = 1;
                            else registers[15] = 0;
                        }break;
                        default: break;
                        }
                    break;

                    case 0xE: 
                        switch (last2){
                        case 0x9E: if(keypad[registers[reg1] & 0x0F]) pc+=2; break;
                        case 0xA1: if(!keypad[registers[reg1] & 0x0F]) pc+=2; break;
                        default: break;
                        }
                    break;

                    case 0xF: 
                        switch (last2){
                        case 0x07:registers[reg1] = delayTimer; break;
                        case 0x0A:{
                            bool isPressed = false;
                            for(size_t i=0;i<sizeof(keypad);i++){
                                if(keypad[i]){
                                    registers[reg1] = i; isPressed = true; break;
                                }
                            }
                            if(!isPressed) pc-=2;
                        }break;
                        case 0x15: delayTimer = registers[reg1]; break;
                        case 0x18: soundTimer = registers[reg1]; break;
                        case 0x1E: index_reg += registers[reg1]; break;
                        case 0x29: index_reg = 0x50+ registers[reg1]*5; break;
                        case 0x33:
                            memory[index_reg+2] = registers[reg1]%10;
                            memory[index_reg+1] = (registers[reg1]%100)/10;
                            memory[index_reg] = registers[reg1]/100;
                        break;
                        case 0x55:{
                            for(int i=0;i<=reg1;i++){
                            memory[index_reg] = registers[i];
                            index_reg++;
                            }
                        }break;
                        case 0x65:{
                            for(int i=0;i<=reg1;i++){
                            registers[i] = memory[index_reg];
                            index_reg++;
                            }
                        }break;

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

                    case 0xC: registers[reg1] = (rand() % 256) & last2; break;

                    case 0xD:{
                        unsigned char reg1value = registers[reg1] % 64;
                        unsigned char reg2value = registers[reg2] % 32;
                        registers[15] = 0;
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
                    }break;
                    default: break;
                }
            }

            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
            SDL_RenderClear(renderer);
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            for(size_t i =0; i<sizeof(display); i++){
                if(display[i]){
                    SDL_RenderDrawPoint(renderer, i%64, i/64);
                }
            }
            SDL_RenderPresent(renderer);

        }
        SDL_Delay(1);// slowed
    }
    fclose(fp);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
    
}