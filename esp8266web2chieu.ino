#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

const char* ssid = "Helloword";
const char* password = "00000000";

ESP8266WebServer server(80);

String sensorData = "{}"; // JSON từ Arduino
bool ledState = false;    // trạng thái LED

const int LED_PIN = 4;

String index_html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<title>ESP8266 + Arduino IoT</title>
<style>
body {
  margin: 0;
  overflow: hidden;
  background: radial-gradient(ellipse at center, #0b0c1b 0%, #000000 100%);
  font-family: 'Verdana', sans-serif;
  color: #ffffff;
  display: flex;
  justify-content: center;
  align-items: center;
  height: 100vh;
  text-align: center;
}
#container {
  background: rgba(0,0,0,0.6);
  padding: 20px 30px;
  border-radius: 15px;
  box-shadow: 0 0 20px rgba(0,255,255,0.5);
}
h2 {
  font-size: 24px;
  margin-bottom: 20px;
}
button {
  padding: 10px 20px;
  margin: 5px;
  font-size: 16px;
  background: #222;
  color: #fff;
  border: 1px solid #555;
  border-radius: 5px;
  cursor: pointer;
}
button:hover { background: #555; }
#data {
  margin-top: 10px;
  font-size: 16px;
}
input[type=range] {
  width: 300px;
  margin-top: 10px;
}
label { display:block; margin: 10px 0; font-size: 16px; }
canvas { position: absolute; top:0; left:0; z-index:-1; }
</style>
</head>
<body>
<canvas id="starCanvas"></canvas>
<div id="container">
  <h2>ESP8266 + Arduino IoT - Vũ trụ huyền bí</h2>
  <button onclick="toggleLed('on')">LED ON</button>
  <button onclick="toggleLed('off')">LED OFF</button>
  <label><input type="checkbox" id="follow" onchange="setFollow(this.checked)"> Follow Potentiometer</label>
  <div id="data">Đang đọc dữ liệu...</div>
  <input type="range" id="slider" min="0" max="1023" value="0">
</div>

<script>
// === Canvas thiên thạch ===
const canvas = document.getElementById('starCanvas');
const ctx = canvas.getContext('2d');
let w = canvas.width = window.innerWidth;
let h = canvas.height = window.innerHeight;

window.addEventListener('resize', ()=>{
  w = canvas.width = window.innerWidth;
  h = canvas.height = window.innerHeight;
});

class Meteor {
  constructor(){ this.reset(); }
  reset(){
    this.x = Math.random()*w;
    this.y = Math.random()*h;
    this.len = 10 + Math.random()*20;
    this.speed = 2 + Math.random()*4;
    this.angle = Math.PI/4 + (Math.random()*Math.PI/8 - Math.PI/16);
    this.opacity = 0.5 + Math.random()*0.5;
  }
  update(){
    this.x += this.speed*Math.cos(this.angle);
    this.y += this.speed*Math.sin(this.angle);
    if(this.x>w || this.y>h) this.reset();
  }
  draw(ctx){
    ctx.strokeStyle = "rgba(255,255,255,"+this.opacity+")";
    ctx.beginPath();
    ctx.moveTo(this.x,this.y);
    ctx.lineTo(this.x-this.len*Math.cos(this.angle), this.y-this.len*Math.sin(this.angle));
    ctx.stroke();
  }
}

const meteors = [];
for(let i=0;i<50;i++) meteors.push(new Meteor());

function animate(){
  ctx.fillStyle = "rgba(0,0,0,0.2)";
  ctx.fillRect(0,0,w,h);
  meteors.forEach(m=>{ m.update(); m.draw(ctx); });
  requestAnimationFrame(animate);
}
animate();

// === ESP8266 IoT logic ===
let slider = document.getElementById('slider');
let followChk = document.getElementById('follow');

async function getData(){
  try{
    let res = await fetch('/sensor');
    let j = await res.json();
    document.getElementById('data').innerText = 
      `Temp: ${j.temp||0} °C | Hum: ${j.humi||0}% | Light: ${j.light||0} | Pot: ${j.pot||0} | LED: ${j.led}`;
    if(followChk.checked){
      slider.value = j.pot||0;
      await fetch('/ledbrightness?value='+Math.round((j.pot||0)/4));
    }
  }catch(e){ console.log(e); }
}

async function toggleLed(state){ await fetch('/led?state='+state); }

function setFollow(f){ followChk.checked = f; }

slider.addEventListener('input', async ()=>{
  await fetch('/ledbrightness?value='+Math.round(slider.value/4));
});

setInterval(getData, 500);
</script>
</body>
</html>
)rawliteral";


// --- Server handlers ---
void handleRoot(){ server.send(200,"text/html",index_html); }

void handleSensor(){
  String data = sensorData;
  if(data.length()>2){
    data.remove(data.length()-1); // bỏ '}'
    data += ",\"led\":" + String(ledState ? "true":"false") + "}";
  } else {
    data = "{\"led\":" + String(ledState ? "true":"false") + "}";
  }
  server.send(200,"application/json",data);
}

void handleLed(){
  if(server.hasArg("state")){
    String s = server.arg("state");
    if(s=="on"){ ledState = true; Serial.println("LED_ON"); }
    else { ledState = false; Serial.println("LED_OFF"); }
  }
  server.send(200,"text/plain","OK");
}

void handleLedBrightness(){
  if(server.hasArg("value")){
    int v = server.arg("value").toInt();
    Serial.println("RGB:"+String(v)+","+String(v)+","+String(v));
  }
  server.send(200,"text/plain","OK");
}

// --- Setup ---
void setup(){
  Serial.begin(9600); // kết nối Arduino
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  WiFi.begin(ssid,password);
  Serial.print("Connecting WiFi");
  while(WiFi.status()!=WL_CONNECTED){
    delay(500);
    Serial.print(".");
  }
  Serial.printf("\nWiFi connected. IP: %s\n",WiFi.localIP().toString().c_str());

  server.on("/", handleRoot);
  server.on("/sensor", handleSensor);
  server.on("/led", handleLed);
  server.on("/ledbrightness", handleLedBrightness);
  server.begin();
}

// --- Loop ---
void loop(){
  server.handleClient();
  if(Serial.available()){
    sensorData = Serial.readStringUntil('\n');
    sensorData.trim();
    Serial.println("Received from Arduino: " + sensorData);
  }
}
