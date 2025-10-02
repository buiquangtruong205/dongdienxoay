#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <WebSocketsServer.h>

const char* ssid     = "Helloword";     // ⚠️ sửa WiFi của bạn
const char* password = "00000000";

ESP8266WebServer server(80);
WebSocketsServer webSocket(81);

const int LED_PIN = D0;    // LED nối D0 (GPIO16)
const int SENSOR_PIN = A0; // Biến trở nối A0 (ADC 10-bit 0-1023)

String index_html = R"rawliteral(
<!doctype html><html><head><meta charset="utf-8"><title>Lab C - WebSocket</title>
<style>
 body { font-family: sans-serif; text-align: center; padding-top: 20px; }
 button { font-size: 1.2rem; padding: 10px 20px; margin: 5px; cursor: pointer; border-radius: 8px; border: 1px solid #ccc; }
 span { font-weight: bold; color: green; }
 pre { height:150px;overflow:auto;background:#f7f7f7;text-align:left;padding:5px;border:1px solid #ddd;}
</style>
</head><body>
 <h3>Lab C — WebSocket realtime</h3>
 <button id="on">LED ON</button><button id="off">LED OFF</button>
 <p>LED: <span id="led">?</span></p>
 <p>Sensor: <span id="sensor">?</span></p>
 <pre id="log"></pre>
 <script>
 const log = (t)=>{ document.getElementById('log').innerText += t + '\\n'; }
 let ws = new WebSocket('ws://'+location.hostname+':81/');
 ws.onopen = ()=>{ log('ws open'); };
 ws.onmessage = (e)=>{
   log('recv: '+e.data);
   try{
     const j=JSON.parse(e.data);
     document.getElementById('led').innerText=j.led;
     document.getElementById('sensor').innerText=j.sensor;
   }catch(err){}
 };
 ws.onclose = ()=>{ log('ws closed'); setTimeout(()=>location.reload(),2000); };
 document.getElementById('on').onclick = ()=> ws.send(JSON.stringify({cmd:'led',state:'on'}));
 document.getElementById('off').onclick = ()=> ws.send(JSON.stringify({cmd:'led',state:'off'}));
 </script>
</body></html>
)rawliteral";

void handleRoot() {
  server.send(200, "text/html", index_html);
}

// Gửi trạng thái LED + Sensor qua WebSocket
void broadcastState() {
  String payload = String("{\"led\":\"") + (digitalRead(LED_PIN) ? "on" : "off")
                 + "\",\"sensor\":" + String(analogRead(SENSOR_PIN)) + "}";
  webSocket.broadcastTXT(payload);
}

// Xử lý sự kiện từ WebSocket
void webSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
  if(type == WStype_TEXT) {
    String msg = String((char*)payload);
    if (msg.indexOf("\"cmd\":\"led\"") >= 0) {
      if (msg.indexOf("\"state\":\"on\"") >= 0) digitalWrite(LED_PIN, HIGH);
      else if (msg.indexOf("\"state\":\"off\"") >= 0) digitalWrite(LED_PIN, LOW);
      broadcastState();
    }
  }
}

unsigned long lastSensor = 0;

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  // Kết nối WiFi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); 
    Serial.print(".");
  }
  Serial.println("\nWiFi connected!");
  Serial.println("IP: " + WiFi.localIP().toString()); // ✅ fix IPAddress -> String

  // Bật web server và websocket
  server.on("/", handleRoot);
  server.begin();

  webSocket.begin();
  webSocket.onEvent(webSocketEvent);

  Serial.println("Servers started");
}

void loop() {
  server.handleClient();
  webSocket.loop();



  
  // Cập nhật sensor mỗi 1 giây
  if (millis() - lastSensor > 1000) {
    lastSensor = millis();
    broadcastState();
  }
}
