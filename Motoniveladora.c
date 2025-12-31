/*
 * File:   MotoniveladoraV2.c
 * Author: JHONNY
 *
 * Created on 20 de Octubre de 2024, 11:04 AM
 * Notas: Al compilar nuevamentepara la verisión 2. del compilador xc8 se pre-
 *        sentaron algunas incompatibilidades en el código que no permitian
 *        construir o compilar el proyecto, en esta version se solucionaron esas
 *        incompatibilidades.
 * 
 * //Relacion de las Marchas       |          Solenoides a Encender
 *   Adelante        Atras (-)     |        Adelante           Atras(-)
 *      1              1           |         (1) 1,6            (-1) 3,6
 *      2              1           |         (2) 2,6            (-2) 3,5,6
 *      3              2           |         (3) 1,5,6          (-3) 3,7
 *      4              2           |         (4) 2,5,6          (-4) 3,5,7
 *      5              3           |         (5) 1,7             
 *      6              3           |         (6) 2,7
 *      7              4           |         (7) 1,5,7           
 *      8              4           |         (8) 2,5,7
 */


#include <xc.h>
#include "Init_Setup.h"
#define _XTAL_FREQ 4000000
#include <stdint.h>
#include <pic16f877a.h>                      //formato uint8_t

#define IR_Atras                    0
#define N                           1
#define IR_Adelante                 2

#define temp 500
#define off_display                 15
#define mostrar_menos               14

__bit mul_flag=0;
uint8_t valor_b,valor_a,mode,cap_marcha,marcha_adel=1,marcha_atr=1,port_flag,port_flag2,flag_corto=0;
//                     0,1,2,3,4,5,6,7,8,9,C,H,,E,r,-
uint8_t D7SAC[16]={0b11000000,0b11111001,0b10100100,0b10110000,0b10011001,     
                   0b10010010,0b10000010,0b11111000,0b10000000,0b10010000,
                   0b11000110,0b10001001,0b10000110,0b10101111,0b10111111,
                   0xFF};  //pd,g,f,e,d,c,b,a,off display
int cont2;

//Subrutinas utilizadas
void Conmutar_Solenoides(uint8_t direccion, uint8_t vel);
unsigned int Check_OC(uint8_t direccion,uint8_t vel);


void __interrupt () Interrupciones (void){
    if(INTCONbits.INTF==1 && INTCONbits.INTE==1){    //Si se activa Int. Externa (sobrecorriente)       
        PORTBbits.RB3=0;                             //Apagar relé de alimentacin principal de bobinas
        flag_corto=1;                                //On bandera de Corto circuito
        INTCONbits.INTF=0;                           //Bajar bandera de Int. Externa    
    }
    if(INTCONbits.TMR0IF){                           //Si es interrupcin por desbordamiento de TMR0 (2.5ms)        
        PORTD=0xFF;
        switch(mul_flag){
            case 0:                
                PORTBbits.RB1=1;                     //Off display a
                PORTBbits.RB2=0;                     //On display b
                PORTD=D7SAC[valor_b];
                mul_flag=1;
                break;
            case 1:                
                PORTBbits.RB2=1;                     //Off display b
                PORTBbits.RB1=0;                     //On display a
                PORTD=D7SAC[valor_a];
                mul_flag=0;
                break;                            
        }        
        TMR0=102;
        INTCONbits.TMR0IF=0;          
    }
    if(PIR1bits.TMR1IF==1 && PIE1bits.TMR1IE==1){
        //Bajar Marcha
        if(PORTBbits.RB7==1)    port_flag=1;                            //Si ha llevado al centro levantar bandera
        if(PORTBbits.RB7==0 && port_flag==1){                           //Si la bandera esta habilitada y se ha movido la palanca
            port_flag=0;
            //Si esta en modo Ir_Atras bajar una marcha mas, para que marcha_atr baje de 1 en 1, es decir
            //cambie de valor ya que en este modo solo se bajan estas marchas y no es el mismo funcionamiento 
            ///que en modo N                        
            marcha_adel++;
            if(mode==IR_Atras) marcha_adel++;
            if(marcha_adel>8) marcha_adel=8;
            if(marcha_adel>=1 && marcha_adel<=2) marcha_atr=1;
            if(marcha_adel>=3 && marcha_adel<=4) marcha_atr=2;
            if(marcha_adel>=5 && marcha_adel<=6) marcha_atr=3;
            if(marcha_adel>=7 && marcha_adel<=8) marcha_atr=4;
            
        }        
        //Aumentar Marcha
        if(PORTBbits.RB6==1)    port_flag2=1;                           //Si ha llevado al centro levantar bandera
        if(PORTBbits.RB6==0 && port_flag2==1){                          //Si la bandera esta habilitada y se ha movido la palanca
            port_flag2=0;            
            marcha_adel--;
            //Si esta en modo Ir_Atras aumentar una marcha mas, para que marcha_atr aumente de 1 en 1, es decir
            //cambie de valor ya que en este modo solo se aumentan estas marchas y no es el mismo funcionamiento 
            ///que en modo N            
            if(mode==IR_Atras) marcha_adel--;                           
            if(marcha_adel<1 || marcha_adel>8) marcha_adel=1;          //para marcha =1, si marcha--=0, si marcha--=255 (tipo entero sin signo), poner a 1 en cualquiera de los casos                    
            //Ajustar Marchas para reversa
            if(marcha_adel>=1 && marcha_adel<=2) marcha_atr=1;         
            if(marcha_adel>=3 && marcha_adel<=4) marcha_atr=2;
            if(marcha_adel>=5 && marcha_adel<=6) marcha_atr=3;
            if(marcha_adel>=7 && marcha_adel<=8) marcha_atr=4;
        }                
        //Cambiar Modos
        if(PORTBbits.RB4==0 && PORTBbits.RB5==1) mode=IR_Atras;         //Si se activa marcha hacia atras
        if(PORTBbits.RB4==1 && PORTBbits.RB5==0) mode=IR_Adelante;
        if(PORTBbits.RB4==1 && PORTBbits.RB5==1) mode=N;                
        TMR1=53036;        
        PIR1bits.TMR1IF=0;
    }              
}

void main(void){
    //Puertos y Pines
    ADCON1bits.PCFG=0b0110;              //Todo digital    
    TRISA=0b111111;                      //Pines de Sensado de Circuito Abierto con Entradas
    TRISB=0b11110001;                    //(0)In señal de Sobrecorriente,(1-2) Salida a Transitores de display,(3)Salida a Rele de sobrecorr.,(4-7) In de palancas     
    TRISC=0;                             //Pines de bobinas y señal de alarma
    TRISD=0;                             //Pines de displays son salidas
    TRISE=0b111;                         //Pines no utilizados como entradas
    PORTB=0;
    PORTC=0XFF;                          //(0-6)Pines de bobinas y alarma,(7) No utilizado
    PORTD=0xFF;
    PORTE=0;
    OPTION_REGbits.nRBPU=1;              //Off Pull up internas
    
    //Configuraicon de Interrupciones
    INTCONbits.TMR0IE=1;                 //On int. por desborde de TMR0
    INTCONbits.TMR0IF=0;                 //Borrar bandera de Interrupción de TMR0
    PIE1bits.TMR1IE=1;                   //On int. por desborde de TMR1
    PIR1bits.TMR1IF=0;                   //Apagar bandera de interrupción de TMR1       
    OPTION_REGbits.INTEDG=1;             //Interrupcion Externa por Flanco de subida
    INTCONbits.INTE=1;                   //On interrupcion Externa
    INTCONbits.INTF=0;                   //Bajar bandera de Int. Esterna    
    INTCONbits.PEIE=1;                   //Habilitar interrupciones por periférico (condicion de TMR1)
    INTCONbits.GIE=1;                    //Habilitar Interrupciones globales
    //Set Timer0 a 2.5ms (multiplexación de displays)
    OPTION_REG=0b11000011;               //(0-2)Presc de 16,(3)Presc. Asignado a TMR0,(4)No importa en este modo,(5)Fuente reloj Interno->temporizador,(6-7)Mant. config de R-Pull-up y flanco de Int. Ext.
    TMR0=101;                            //Carga Timer0 para desbordamiento cada 2.5ms    
    //Set Timer1 a 100ms (muestreo de los estados de las palancas)
    T1CON=0b110001;                      //(5-4)Presc=8,(3) Osc dedicado de TMR1 off,(2)No importa en este modo,(1)Modo temporizador,(0)TMR1 On
    TMR1=53036;    
    mode=N;
    //Mostrar 88 en display
    while(cont2<1000){
        valor_a=8;
        valor_b=8;
        __delay_ms(1);
        cont2++;
    }    
    cont2=0;
    while(cont2<250){
        valor_a=off_display;
        valor_b=off_display;
        __delay_ms(1);
        cont2++;
        
    }
    //Mostrar Mensaje Inicial (Iniciales de CHAMPION->CH)
    cont2=0;
    while(cont2<1500){
        valor_a=10;
        valor_b=11;
        __delay_ms(1);
        cont2++;
    }            
    cont2=0;
    while(cont2<250){
        valor_a=off_display;
        valor_b=off_display;
        __delay_ms(1);
        cont2++;        
    }    
    PORTBbits.RB3=1;                    //On Relé de Alimentación de Bobinas
    
    while(1){   
        //Modo neutro
        while(mode==N && !flag_corto){                      //!flag_corto, si se activa se romperan todos los ciclos y condicionales donde aparezca para bloquear el sistema
            PORTC=0b1111111;                                //Apagar bobinas y alarma
            //Mostrar Marcha actual hacia adelante
            valor_a=off_display;
            valor_b=marcha_adel;      
            cont2=0;
            while(mode==N && cont2<temp && !flag_corto){
                __delay_ms(1);
                cont2++;
            }                        
            valor_a=mostrar_menos;
            valor_b=marcha_atr;
            cont2=0;
            while(mode==N && cont2<temp && !flag_corto){
                __delay_ms(1);
                cont2++;
            }                        
        }
        //Modo reversa
        while(mode==IR_Atras && !flag_corto){                          
            //Verificar que no haya circuito abierto
            cont2=0;            
            do{                                                                     //Esperar durante max 100ms a detectar voltaje en las bobinas corresp.
                Conmutar_Solenoides(IR_Atras,marcha_atr);                           //para la marcha selecionada. El maximo valor al que puede llegar
                //Mostrar marcha actual
                valor_a=mostrar_menos;
                valor_b=marcha_atr;                                
                __delay_ms(1);                                                      //cont2 es a 100, luego se rompe el ciclo. El funcionamiento para el 
                cont2++;                                                            //modo de ir adelante es el mismo
            }while(mode==IR_Atras && cont2<100 && Check_OC(IR_Atras,marcha_atr)==0 && !flag_corto);
            //Si todo esta bien
            if(cont2<100 && !flag_corto)    Conmutar_Solenoides(IR_Atras,marcha_atr);//Si pasaron menos de 100ms                                                                                                  
            //Si hay cto. abierto mostrar error
            else{                                                                   //Aqui, se rompio el cilo y cont2 vale 100, no entra al if anterior                                
                cap_marcha=marcha_atr;
                PORTC=0b1111111;                                                    //Apagar bobinas y alarma                                
                //Mostrar marcha actual que entra a error por un tiempo mas (100ms)
                cont2=0;
                while(cont2<100 && !flag_corto){
                    __delay_ms(1);
                    cont2++;
                }
                while(mode!=N && cap_marcha==marcha_atr && !flag_corto){            //Mostrar error mientras no se ponga en neutro, o no se cambie la marcha
                    valor_a=12;
                    valor_b=13;
                    cont2=0;
                    while(mode!=N && cap_marcha==marcha_atr && cont2<250 && !flag_corto){
                        valor_a=12;
                        valor_b=13;
                        __delay_ms(1);
                        cont2++;
                    }
                    cont2=0;
                    while(mode!=N && cap_marcha==marcha_atr && cont2<250 && !flag_corto){
                        valor_a=off_display;
                        valor_b=off_display;
                        __delay_ms(1);
                        cont2++;
                    }
                }                
            }   
        }
        //Modo Adelante
        while(mode==IR_Adelante&& !flag_corto){                                                                       
            //Verificar que no haya circuito abierto
            cont2=0;
            do{//Funcionamiento igual al modo de IR_Atras
                Conmutar_Solenoides(IR_Adelante,marcha_adel);
                //Mostrar marcha actual
                valor_a=off_display;
                valor_b=marcha_adel;                              
                __delay_ms(1);
                cont2++;
            }while(mode==IR_Adelante && cont2<100 && Check_OC(IR_Adelante,marcha_adel)==0 && !flag_corto);                        
            //Si todo esta bien
            if(cont2<100 && !flag_corto)    Conmutar_Solenoides(IR_Adelante,marcha_adel);                                                                                                  
            //Si hay cto. abierto mostrar error
            else{
                cap_marcha=marcha_adel;
                PORTC=0b1111111;                                                    //Apagar bobinas y alarma                                                            
                //Mostrar marcha actual que entra a error por un tiempo mas (100ms)
                cont2=0;
                while(cont2<100 && !flag_corto){
                    __delay_ms(1);
                    cont2++;
                }
                while(mode!=N && cap_marcha==marcha_adel && !flag_corto){
                    valor_a=12;
                    valor_b=13;
                    cont2=0;
                    while(mode!=N && cap_marcha==marcha_adel && cont2<250 && !flag_corto){
                        valor_a=12;
                        valor_b=13;
                        __delay_ms(1);
                        cont2++;
                    }
                    cont2=0;
                    while(mode!=N && cap_marcha==marcha_adel && cont2<250 && !flag_corto){
                        valor_a=off_display;
                        valor_b=off_display;
                        __delay_ms(1);
                        cont2++;
                    }
                }                            
            }
        }
        if(flag_corto){            
            PORTC=0b1111111;                                                            //Apagar bobinas y alarma                
            valor_a=12;
            valor_b=13;
            while(mode!=N)  continue;                                                   //Esperar a que se ponga Neutro           
            __delay_ms(500);
            flag_corto=0;
            PORTBbits.RB3=1;                                                            //On relé de alimentacin principal de bobinas
        }
    }    
}

//Activa los solenoides de acuerdo a la marcha que se ponga y su dirección
void Conmutar_Solenoides(uint8_t direccion, uint8_t vel){
    if(direccion==IR_Adelante){
        switch(vel){
            case 1: PORTC=0b1101110; break;              
            case 2: PORTC=0b1101101; break;
            case 3: PORTC=0b1100110; break;                                
            case 4: PORTC=0b1100101; break;                                
            case 5: PORTC=0b1011110; break;                                
            case 6: PORTC=0b1011101; break;                                
            case 7: PORTC=0b1010110; break;                                
            case 8: PORTC=0b1010101; break;                               
        }
    }
    else if(direccion==IR_Atras){
        switch(vel){                            //Bit 7 activa la alarma
            case 1: PORTC=0b0101011; break;                
            case 2: PORTC=0b0100011; break;                
            case 3: PORTC=0b0011011; break;                
            case 4: PORTC=0b0010011; break;                
        }
    }
}

//Verificar que para cada velocidad no hayan señales de circuito abierto
unsigned int Check_OC(uint8_t direccion,uint8_t vel){       
    if(direccion==IR_Adelante){
        if(vel==1){
            if(PORTAbits.RA0==0 && PORTAbits.RA4==0) return 1; 
            else return 0;         
        }        
        if(vel==2){
            if(PORTAbits.RA1==0 && PORTAbits.RA4==0) return 1; 
            else return 0;        
        }                
        if(vel==3){ 
            if(PORTAbits.RA0==0 && PORTAbits.RA3==0 && PORTAbits.RA4==0) return 1; 
            else return 0;        
        }
        if(vel==4){ 
            if(PORTAbits.RA1==0 && PORTAbits.RA3==0 && PORTAbits.RA4==0) return 1; 
            else return 0;        
        }                     
        if(vel==5){
            if(PORTAbits.RA0==0 && PORTAbits.RA5==0) return 1; 
            else return 0;        
        }        
        if(vel==6){
            if(PORTAbits.RA1==0 && PORTAbits.RA5==0) return 1; 
            else return 0;        
        }                
        if(vel==7){ 
            if(PORTAbits.RA0==0 && PORTAbits.RA3==0 && PORTAbits.RA5==0) return 1; 
            else return 0;        
        }
        if(vel==8){ 
            if(PORTAbits.RA1==0 && PORTAbits.RA3==0 && PORTAbits.RA5==0) return 1; 
            else return 0;        
        }                                            
    }
    if(direccion==IR_Atras){
        if(vel==1){
            if(PORTAbits.RA2==0 && PORTAbits.RA4==0) return 1; 
            else return 0;        
        }        
        if(vel==2){
            if(PORTAbits.RA2==0 && PORTAbits.RA3==0 && PORTAbits.RA4==0) return 1; 
            else return 0;        
        }                
        if(vel==3){ 
            if(PORTAbits.RA2==0 && PORTAbits.RA5==0) return 1; 
            else return 0;        
        }
        if(vel==4){ 
            if(PORTAbits.RA2==0 && PORTAbits.RA3==0 && PORTAbits.RA5==0) return 1; 
            else return 0;        
        }                                                               
    }    
}
//https://www.kitelectronica.com/2016/03/eliminar-ruidos-electricos-pic.html