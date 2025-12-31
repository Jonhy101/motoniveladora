/* 
 * File: EUSART.H  
 * Author: THR-1
 * Comments:
 * Revision history:  
 * Funciones Disponibles:
 *  Si se usa "direct_assig_setup"
 *      EUSART_Init(valor registro,tipo velocidad): Configura puerto serial del microcontrolador como puerto, velocidad.
 *                  valor registro:entre 0 y 255; tipo velocidad: High_Speed o Low_Speed;  Ej: EUSART_Init(10,High_Speed).
 *      Esta función es mas precisa, algunos valores de registro no se calculan con el valor correcto y genera fallas, aún 
 *      asi la otra función se ejecuta bien para la mayoría de valores.
 *  Si no se define entonces:
 *      EUSART_Init(baudios,tipo velocidad): Configura puerto serial del microcontrolador como puerto, velocidad.
 *                  tipo velocidad: High_Speed o Low_Speed;  Ej: EUSART_Init(9600,High_Speed).
 *  EUSART_Writech: Para escribir un solo caracter desde el microncontrolador, tipo de variable
 *                  usada debe ser tipo char, por ejemplo definida asi: char t.
 *  EUSART_Write: Para escribir cadena de caracteres desde el microcontrolador, las variables
 *                usadas deben ser arreglos obligatoriamente
 *  EUSART_Readch: Rutina para Leer un solo caracter
 *  EUSART_Read: Para leer Cadena de caracteres hasta que se presione la tecla enter 
 *               (valor numerico 13 en ASCII)
 *  EUSART_Read2: Para leer Cadena de caracteres hasta que se encuentre el caracter nulo, para comunicación
 *              entre 2 micros
 */


#define High_Speed 'H'
#define Low_Speed 'L'
#ifndef direct_assig_setup
void EUSART_Init (unsigned long baud_rate, char speed){           
    baud_rate/=100;                                  //reducir ceros, para reducir tamamaño de la operacion en calculo de SPBRG    
 //Realizar las configuraciones inciales del Puerto Serie, tanto para transmisión y recepción 
    //Pines de salida y entrada    
    TRISCbits.TRISC7=1;
    TRISCbits.TRISC6=0;                              //Configurar RC7 como entrada (RX), RC6 como salida (TX)
    //Limpiar Puerto
    PORTC=0;
  //Configuracion para Transmision USART
    //Baud Rate (Velocidad)-->Basado en Hojade datos, para asignación directa ver datasheet pag 114. 
    //se puede asignar manualmente de acuerto a la tabla y dar valores a BRGH y SPBRG, si es asi comentar los siguientes 2 if.
    BAUDCONbits.BRG16=0;                             //Baud generator de 8 bits
    if(speed=='L'){
        TXSTAbits.BRGH=0;                            //Baja Velocidad    
        if(baud_rate==24 && _XTAL_FREQ==40000000) SPBRG=255;     //se asigna directamente porque al hacer la operacion en este valor se rebasa el valor        
        else{
            if(baud_rate==12 && _XTAL_FREQ==20000000)   SPBRG=255;
            else{
                SPBRG=0xFF&((_XTAL_FREQ/100)/(64*baud_rate))-1;      //operacion en forma indirecta, el registro SPBRG es de solo 8 bits, las opecaiones
                                                                     //dentro del calculo son muy grandes para este tamaño, la operacion 64*9600 se pasa
            }                                                        //a 64*96 para reducir tamaño de la operacion, se divide para mantener el valor la Frec./100.               
        }
    }
    if(speed=='H'){
       TXSTAbits.BRGH=1;                     //Alta Velocidad 
       if(baud_rate==96 && _XTAL_FREQ==40000000)    SPBRG=255;
       else{
           if(baud_rate==24 && _XTAL_FREQ==20000000)    SPBRG=255;
           else SPBRG=((_XTAL_FREQ/100)/(16*baud_rate))-1; 
       }           
    }
  
    //Habilitar Puerto Serial
    TXSTAbits.SYNC=0;                        //Transmisión Asíncrona
    RCSTAbits.SPEN=1;                        //Habiilitar Puerto    
    BAUDCONbits.RXDTP=0;                     //Datos recibidos no invertidos
    TXSTAbits.TX9=0;                         //TX de 9 bits apagada
    RCSTAbits.RX9=0;                         //RX de 9 bits apagada   
    TXSTAbits.TXEN=1;                        //Habilitar Transmisión
    RCSTAbits.CREN=1;                        //Habilitar Recepción
    //Configuración para Recepción USART
    
    RCSTAbits.CREN=1;                        //Habilitar Recepción          
}
#else
void EUSART_Init (unsigned char SR, char speed){               
 //Realizar las configuraciones inciales del Puerto Serie, tanto para transmisión y recepción 
    //Pines de salida y entrada    
    TRISCbits.TRISC7=1;
    TRISCbits.TRISC6=0;                              //Configurar RC7 como entrada (RX), RC6 como salida (TX)
    //Limpiar Puerto
    PORTC=0;
  //Configuracion para Transmision USART
    //Baud Rate (Velocidad)-->Basado en Hojade datos, para asignación directa ver datasheet pag 114. 
    SPBRG=SR;                                        //Asignar el valor para la velocidad deseada        
    BAUDCONbits.BRG16=0;                             //Baud generator de 8 bits
    if(speed=='L')  TXSTAbits.BRGH=0;                //Baja Velocidad                         
    if(speed=='H')  TXSTAbits.BRGH=1;                //Alta Velocidad                        
    //Habilitar Puerto Serial
    TXSTAbits.SYNC=0;                        //Transmisión Asíncrona
    RCSTAbits.SPEN=1;                        //Habiilitar Puerto    
    BAUDCONbits.RXDTP=0;                     //Datos recibidos no invertidos
    TXSTAbits.TX9=0;                         //TX de 9 bits apagada
    RCSTAbits.RX9=0;                         //RX de 9 bits apagada   
    TXSTAbits.TXEN=1;                        //Habilitar Transmisión
    RCSTAbits.CREN=1;                        //Habilitar Recepción
    //Configuración para Recepción USART
    
    RCSTAbits.CREN=1;                        //Habilitar Recepción          
}
#endif
    
    
void putch(unsigned char data) {                  //funcion necesaria para que funcione printf, se puede usar para otras tambien
  
  while(TXSTAbits.TRMT==0)  continue;             //Mientras el registro este lleno no hace nada, es decir mientras esta enviando
                                                  //continue-> no se rompe el ciclo, se omiten las instrucciones consiguientes
                                                  //y se reevalua la expresion en while (estado el registro), equivale a poner while(expresion){}                              
  TXREG = data;                                   //cuando el registro esta vacio, se envia el caracter
}
void EUSART_Writech(unsigned char data) {          //Rutina independiente para escritura de carater, copia de rutina putch  
  while(TXSTAbits.TRMT==0)  continue;                                                                                                             
  TXREG = data;                                   
}
//Rutina para escribir desde el puerto del microncontrolador    
void EUSART_Write(unsigned char* text){            //cadena de caracteres de tipo char, se usa puntero "*" para ver inicio y fin de la cadena, tamaño no esta definido, se usa para acceder a ella
                                                  //se usa porque el tamaño del arreglo cadena no es siempre el mismo y el caracter nulo (caracter del final) no estara siempre en la misma posicion.
    while(*text !=0x00){                          //mientras el último valor de la cadena sea diferente
                                                  //del caracter nulo
        putch(*text);                             //transmite los caracteres de cadena
        text++;                                   //incrementa la ubicación de los caracteres en cadena para enviar el siguiente caracter de cadena                 
    }    
}
//Rutina para lectura de un solo caracter:
char EUSART_Readch(){
    while(!PIR1bits.RCIF){}    //continue;  
    return RCREG;        
}

//char USART_getch(char caracter){
//    while(!PIR1bits.RCIF) continue;
//    caracter=RCREG;
//}
//void USART_Read(char *text_out,unsigned int length){
//    unsigned int i;
//    for( i=0; i<length; i++) {
//        text_out[i]=EUSART_Readch();
//    if (text_out[i]==13) break;
//    }
//}
//Rutina para lectura de Cadenas:
void EUSART_Read(char *text_out){
    unsigned int i=0;
    memset(text_out,'\0',strlen(text_out));       //borrar string text_out: asignar '\0' a cada elemento (con memset)
                                                  //del string, se hara hasta el numero de tamaño (encontrado con strlen) que tenga
    while(1) {
        text_out[i]=EUSART_Readch();
        if (text_out[i]==13) break;               //si se recibe equivalente ascci de nueva linea \n
        i++;
    }
}

void EUSART_Read2(char *text_out2){
    PIE1bits.RCIE=0;                              //Off int. por recepcion EUSART  mientras se lee puerto serie
    unsigned int i=0;
    memset(text_out2,'\0',strlen(text_out2));   
    while(1){
        text_out2[i]=EUSART_Readch();               
        if(text_out2[i]==' ') break;              //si caracter leido es caracter nulo
        i++;
    }
}


