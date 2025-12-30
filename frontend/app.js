const BROKER = "broker.hivemq.com";
const PORT = 8000;
const TOPIC = "yp/vibraguard/edge/data";

const ctx = document.getElementById("vibrationChart").getContext('2d');
const chart = new Chart(ctx, {
    type: 'line',
    data:{
        labels: [],
        datasets : [{
            label:'Vibration (G)',
            data: [],
            borderColor: '#e94560',
            borderWidth: 2,
            tension: 0.1,
            pointRadius: 0
        }]
    }, 
    options: {
        scale: {
            y: { beginAtZero: true, suggestedMax: 10},
            x: { display: false }
        },
        animation: false
    }
});

const clientID = "WebClient-" + Math.random().toString(16).substr(2,8);
const client = new Paho.MQTT.Client(BROKER, PORT, "/mqtt", clientID);

client.onConnectionLost = onConnectionLost;
client.onMessageArrived = onMessageArrived;

console.log("Connecting to Broker...");
client.connect({
    onSuccess: onConnect,
    onFailure: onFailure,
    keepAliveInterval: 30
});

function onConnect(){
    console.log("Connected to HiveMQ via WebSockets!");
    document.getElementById("connection-status").innerText = "Connected";
    document.getElementById("connection-status").className = "status-badge connected";
    client.subscribe(TOPIC);
}

function onFailure(e){
    console.log("Connection Failed!",e);
    document.getElementById("connection-status").innerText = "FAILED";
}

function onConnectionLost(responseObject){
    if (responseObject.errorCode !== 0) {
        console.log("Connection Lost: "+ responseObject.errorMessage);
        document.getElementById("connection-status").innerText = "DISCONNECTED";
        document.getElementById("connection-status").className = "status-badge disconnected";
    }
}

function onMessageArrived(message){
    const value = parseFloat(message.payloadString);
    document.getElementById("vibration-value").innerText = value.toFixed(2);
    addDataToChart(value);
}

function addDataToChart(value){
    const timestamp = new Date().toLocaleTimeString([], { minute: '2-digit', second: '2-digit' });

    chart.data.labels.push(timestamp);
    chart.data.datasets[0].data.push(value);
    if (chart.data.labels.length > 1000) {
        chart.data.labels.shift();
        chart.data.datasets[0].data.shift();
    }
    chart.update();
}
