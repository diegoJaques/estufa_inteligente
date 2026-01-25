  #include <WiFi.h>                                                                                                                                   
  #include <PubSubClient.h>                                                                                                                           
  #include <DHTesp.h>                                                                                                                                 
                                                                                                                                                      
  // ============ CONFIGURAÇÃO DE HARDWARE ============                                                                                               
  const int DHT_PIN = 15;                                                                                                                             
  const int LED_PIN = 2;                                                                                                                              
  const int LDR_PIN = 34;                                                                                                                             
                                                                                                                                                      
  const float GAMMA = 0.7;                                                                                                                            
  const float RL10 = 50;                                                                                                                              
                                                                                                                                                      
  float limiteUmidade = 50.0;                                                                                                                         
                                                                                                                                                      
  // ============ CONFIGURAÇÃO WiFi ============                                                                                                      
  const char* SSID = "Wokwi-GUEST";                                                                                                                   
  const char* PASSWORD = "";                                                                                                                          
                                                                                                                                                      
  // ============ CONFIGURAÇÃO MQTT - HiveMQ (Dashboard React) ============                                                                           
  const char* BROKER_HIVEMQ = "broker.hivemq.com";                                                                                                    
  const int PORTA_HIVEMQ = 1883;                                                                                                                      
                                                                                                                                                      
  // ============ CONFIGURAÇÃO MQTT - UBIDOTS ============                                                                                            
  const char* BROKER_UBIDOTS = "industrial.api.ubidots.com";                                                                                          
  const int PORTA_UBIDOTS = 1883;                                                                                                                     
  const char* UBIDOTS_TOKEN = "BBUS-MRdwuXTncJ0rmSxvqRiN38SDxjwImZ";  // Token do Device                                                              
  const char* DEVICE_LABEL = "estufa-inteligente";                                                                                                    
                                                                                                                                                      
  // ============ CLIENTES MQTT ============                                                                                                          
  String clientId;                                                                                                                                    
  WiFiClient espClientHiveMQ;                                                                                                                         
  WiFiClient espClientUbidots;                                                                                                                        
  PubSubClient clientHiveMQ(espClientHiveMQ);                                                                                                         
  PubSubClient clientUbidots(espClientUbidots);                                                                                                       
  DHTesp dht;                                                                                                                                         
                                                                                                                                                      
  // ============ FUNÇÃO DE CÁLCULO DE LUX  ============                                                                            
  float calcularLux(int valor) {                                                                                                                      
    if (valor <= 0 || valor >= 4095) return 0;                                                                                                        
    float voltage = valor / 4095.0 * 3.3;                                                                                                             
    float divisor = 1.0 - voltage / 3.3;                                                                                                              
    if (divisor <= 0.001) divisor = 0.001;                                                                                                            
    float resistance = 2000.0 * voltage / divisor;                                                                                                    
    float lux = pow(RL10 * 1e3 * pow(10, GAMMA) / resistance, 1.0 / GAMMA);                                                                           
    if (isnan(lux) || isinf(lux) || lux > 100000) return 0;                                                                                           
    return lux;                                                                                                                                       
  }                                                                                                                                                   
                                                                                                                                                      
  // ============ CALLBACK MQTT  ============                                                                                       
  void callback(char* topic, byte* payload, unsigned int length) {                                                                                    
    String msg = "";                                                                                                                                  
    for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];                                                                                
                                                                                                                                                      
    Serial.println("Recebido HiveMQ: " + msg);                                                                                                        
                                                                                                                                                      
    float valor = msg.toFloat();                                                                                                                      
    if (valor > 0 && valor <= 100) {                                                                                                                  
      limiteUmidade = valor;                                                                                                                          
      Serial.println("Novo limite: " + String(limiteUmidade) + "%");                                                                                  
    }                                                                                                                                                 
  }                                                                                                                                                   
                                                                                                                                                      
  // ============ SETUP ============                                                                                                                  
  void setup() {                                                                                                                                      
    Serial.begin(115200);                                                                                                                             
    pinMode(LED_PIN, OUTPUT);                                                                                                                         
    dht.setup(DHT_PIN, DHTesp::DHT22);                                                                                                                
                                                                                                                                                      
    clientId = "esp32_" + String(random(10000, 99999));                                                                                               
                                                                                                                                                      
    // Conectar WiFi                                                                                                                                  
    Serial.print("Conectando WiFi");                                                                                                                  
    WiFi.begin(SSID, PASSWORD);                                                                                                                       
    while (WiFi.status() != WL_CONNECTED) {                                                                                                           
      delay(500);                                                                                                                                     
      Serial.print(".");                                                                                                                              
    }                                                                                                                                                 
    Serial.println(" OK!");                                                                                                                           
                                                                                                                                                      
    // Configurar cliente HiveMQ (Dashboard React)                                                                                                    
    clientHiveMQ.setServer(BROKER_HIVEMQ, PORTA_HIVEMQ);                                                                                              
    clientHiveMQ.setCallback(callback);                                                                                                               
                                                                                                                                                      
    // Configurar cliente Ubidots                                                                                                                     
    clientUbidots.setServer(BROKER_UBIDOTS, PORTA_UBIDOTS);                                                                                           
                                                                                                                                                      
    Serial.println("Sistema iniciado!");                                                                                                              
  }                                                                                                                                                   
                                                                                                                                                      
  // ============ RECONEXÃO MQTT ============                                                                                                         
  void reconnectHiveMQ() {                                                                                                                            
    if (!clientHiveMQ.connected()) {                                                                                                                  
      Serial.print("Conectando HiveMQ...");                                                                                                           
      if (clientHiveMQ.connect(clientId.c_str())) {                                                                                                   
        Serial.println(" OK!");                                                                                                                       
        clientHiveMQ.subscribe("estufa/diego/atuador");                                                                                               
      } else {                                                                                                                                        
        Serial.print(" Falhou (rc=");                                                                                                                 
        Serial.print(clientHiveMQ.state());                                                                                                           
        Serial.println(")");                                                                                                                          
      }                                                                                                                                               
    }                                                                                                                                                 
  }                                                                                                                                                   
                                                                                                                                                      
  void reconnectUbidots() {                                                                                                                           
    if (!clientUbidots.connected()) {                                                                                                                 
      Serial.print("Conectando Ubidots...");                                                                                                          
      String clientIdUbi = clientId + "_ubi";                                                                                                         
      if (clientUbidots.connect(clientIdUbi.c_str(), UBIDOTS_TOKEN, "")) {                                                                            
        Serial.println(" OK!");                                                                                                                       
      } else {                                                                                                                                        
        Serial.print(" Falhou (rc=");                                                                                                                 
        Serial.print(clientUbidots.state());                                                                                                          
        Serial.println(")");                                                                                                                          
      }                                                                                                                                               
    }                                                                                                                                                 
  }                                                                                                                                                   
                                                                                                                                                      
  // ============ LOOP PRINCIPAL ============                                                                                                         
  void loop() {                                                                                                                                       
    // Manter conexões ativas                                                                                                                         
    reconnectHiveMQ();                                                                                                                                
    reconnectUbidots();                                                                                                                               
                                                                                                                                                      
    clientHiveMQ.loop();                                                                                                                              
    clientUbidots.loop();                                                                                                                             
                                                                                                                                                      
    // Ler sensores (mantido original)                                                                                                                
    TempAndHumidity data = dht.getTempAndHumidity();                                                                                                  
    float lux = calcularLux(analogRead(LDR_PIN));                                                                                                     
                                                                                                                                                      
    if (isnan(data.temperature) || isnan(data.humidity)) {                                                                                            
      Serial.println("Erro DHT!");                                                                                                                    
      delay(2000);                                                                                                                                    
      return;                                                                                                                                         
    }                                                                                                                                                 
                                                                                                                                                      
    // Controle do LED                                                                                                             
    digitalWrite(LED_PIN, data.humidity < limiteUmidade ? HIGH : LOW);                                                                                
    int ledStatus = digitalRead(LED_PIN);                                                                                                             
    String ledStatusStr = ledStatus ? "ON" : "OFF";                                                                                                   
                                                                                                                                                      
    // ============ PUBLICAR NO HIVEMQ (Dashboard React) ============                                                                                 
    if (clientHiveMQ.connected()) {                                                                                                                   
      clientHiveMQ.publish("estufa/diego/temperatura", String(data.temperature, 1).c_str());                                                          
      clientHiveMQ.publish("estufa/diego/umidade", String(data.humidity, 1).c_str());                                                                 
      clientHiveMQ.publish("estufa/diego/luminosidade", String(lux, 1).c_str());                                                                      
      clientHiveMQ.publish("estufa/diego/status_led", ledStatusStr.c_str());                                                                          
      clientHiveMQ.publish("estufa/diego/limite", String(limiteUmidade, 0).c_str());                                                                  
      Serial.print("✓ HiveMQ | ");                                                                                                                    
    } else {                                                                                                                                          
      Serial.print("✗ HiveMQ | ");                                                                                                                    
    }                                                                                                                                                 
                                                                                                                                                      
    // ============ PUBLICAR NO UBIDOTS ============                                                                                                  
    if (clientUbidots.connected()) {                                                                                                                  
      // Formato Ubidots: /v1.6/devices/{device-label}                                                                                                
      String topic = "/v1.6/devices/" + String(DEVICE_LABEL);                                                                                         
                                                                                                                                                      
      // Payload JSON (formato Ubidots)                                                                                                               
      String payload = "{";                                                                                                                           
      payload += "\"temperatura-c\":" + String(data.temperature, 1) + ",";                                                                            
      payload += "\"umidade\":" + String(data.humidity, 1) + ",";                                                                                     
      payload += "\"luminosidade\":" + String(lux, 1) + ",";                                                                                          
      payload += "\"led-status\":" + String(ledStatus);                                                                                               
      payload += "}";                                                                                                                                 
                                                                                                                                                      
      clientUbidots.publish(topic.c_str(), payload.c_str());                                                                                          
      Serial.println("✓ Ubidots");                                                                                                                    
    } else {                                                                                                                                          
      Serial.println("✗ Ubidots");                                                                                                                    
    }                                                                                                                                                 
                                                                                                                                                      
    // Log formatado (mantido original)                                                                                                               
    Serial.printf("T:%.1f°C | U:%.1f%% | L:%.1f lux | LED:%s | Limite:%.0f%%\n",                                                                      
      data.temperature, data.humidity, lux, ledStatusStr.c_str(), limiteUmidade);                                                                     
    Serial.println("----------------------------------------");                                                                                       
                                                                                                                                                      
    delay(2000);                                                                                                                                      
  }                                                                                                                                                   
   