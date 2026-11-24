//imediatamente uma após a outra

String palavra;
String dado;
String palavra_2;

boolean novaPalavra = false;
boolean novoDado = false;
boolean nova_palavra_2 = false;

//leitura da serial
void serialEvent() {
  // captura os caracteres da palavra serial
  while (Serial.available()) {
    char inChar = (char)Serial.read();
    palavra += inChar;
    // identifica o fim da palavra
    if (inChar == '&') {
      //exibir_palavra(palavra);
      novaPalavra = true;
      break;
    }
  }
}

//leitura da serial
void serial2Event() {
  // captura os caracteres da palavra serial2
  while (Serial2.available()) {
    //Serial.println(palavra_2);
    delay(1);  //por alguma razão o arduino perde caracteres da serial se não houver esse delay
    char inChar2 = (char)Serial2.read();
    palavra_2 += inChar2;
    // identifica o fim da palavra
    //Serial.println(palavra_2);
    if (inChar2 == '&') {
      nova_palavra_2 = true;
      break;
    }
  }
}

void serial1Event() {  //utilizado como substituto do serial 2 na placa protótipo
  // captura os caracteres da palavra serial1
  while (Serial1.available()) {
    char inChar1 = (char)Serial1.read();
    // identifica o fim da palavra
    if (inChar1 == '&') {
      novoDado = true;
      break;
    }
    dado += inChar1;
  }
}

//leitura da serial 3
void serialEvent3() {
  // captura os caracteres da palavra serial3
  while (Serial3.available()) {
    char inChar3 = (char)Serial3.read();
    // identifica o fim da palavra
    if (inChar3 == '&') {
      novoDado = true;
      break;
    }
    dado += inChar3;
  }
}
