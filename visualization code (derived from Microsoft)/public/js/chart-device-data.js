/* eslint-disable max-classes-per-file */
/* eslint-disable no-restricted-globals */
/* eslint-disable no-undef */
$(document).ready(() => {
  // if deployed to a site supporting SSL, use wss://
  const protocol = document.location.protocol.startsWith('https') ? 'wss://' : 'ws://';
  const webSocket = new WebSocket(protocol + location.host);

  // A class for holding the last N points of telemetry for a device
  class DeviceData {
  	constructor(deviceId) {
    	this.deviceId = deviceId;
    	this.maxLen = 50;
    	this.timeData = new Array(this.maxLen);
    	this.buzzerData = new Array(this.maxLen);
    	this.heartRateData = new Array(this.maxLen);
    	this.aqiData = new Array(this.maxLen);
  	}

  	addData(time, buzzer_triggered, heart_rate, AQI) {
    	this.timeData.push(time);
    	this.buzzerData.push(buzzer_triggered || null);
    	this.heartRateData.push(heart_rate || null);
    	this.aqiData.push(AQI || null);

    	if (this.timeData.length > this.maxLen) {
      	this.timeData.shift();
      	this.buzzerData.shift();
      	this.heartRateData.shift();
      	this.aqiData.shift();
    	}
  	}
  }


  // All the devices in the list (those that have been sending telemetry)
  class TrackedDevices {
    constructor() {
      this.devices = [];
    }

    // Find a device based on its Id
    findDevice(deviceId) {
      for (let i = 0; i < this.devices.length; ++i) {
        if (this.devices[i].deviceId === deviceId) {
          return this.devices[i];
        }
      }

      return undefined;
    }

    getDevicesCount() {
      return this.devices.length;
    }
  }

  const trackedDevices = new TrackedDevices();

  // Define the chart axes
  const chartData = {
  datasets: [
    {
      fill: false,
      label: 'buzzer_triggered',
      yAxisID: 'buzzer_triggered',
      borderColor: 'rgba(255, 204, 0, 1)',
      backgroundColor: 'rgba(255, 204, 0, 0.4)',
      spanGaps: true,
    },
    {
      fill: false,
      label: 'heart_rate',
      yAxisID: 'heart_rate',
      borderColor: 'rgba(24, 120, 240, 1)',
      backgroundColor: 'rgba(24, 120, 240, 0.4)',
      spanGaps: true,
    },
    {
      fill: false,
      label: 'AQI',
      yAxisID: 'AQI',
      borderColor: 'rgba(200, 200, 240, 1)',
      backgroundColor: 'rgba(200, 200, 240, 0.4)',
      spanGaps: true,
    }
  ]
};

const chartOptions = {
  scales: {
    yAxes: [
      {
        id: 'buzzer_triggered',
        type: 'linear',
        scaleLabel: {
          labelString: 'Buzzer',
          display: true,
        },
        position: 'left',
        ticks: { suggestedMin: 0, suggestedMax: 1, beginAtZero: true }
      },
      {
        id: 'heart_rate',
        type: 'linear',
        scaleLabel: {
          labelString: 'Heart Rate',
          display: true,
        },
        position: 'right',
        ticks: { suggestedMin: 60, suggestedMax: 150, beginAtZero: true }
      },
      {
        id: 'AQI',
        type: 'linear',
        scaleLabel: {
          labelString: 'AQI',
          display: true,
        },
        position: 'right',
        ticks: { suggestedMin: 0, suggestedMax: 4, beginAtZero: true }
      }
    ]
  }
};


  // Get the context of the canvas element we want to select
  const ctx = document.getElementById('iotChart').getContext('2d');
  const myLineChart = new Chart(
    ctx,
    {
      type: 'line',
      data: chartData,
      options: chartOptions,
    });

  // Manage a list of devices in the UI, and update which device data the chart is showing
  // based on selection
  let needsAutoSelect = true;
  const deviceCount = document.getElementById('deviceCount');
  const listOfDevices = document.getElementById('listOfDevices');
  function OnSelectionChange() {
    const device = trackedDevices.findDevice(listOfDevices[listOfDevices.selectedIndex].text);
    chartData.labels = device.timeData;
    chartData.datasets[0].data = device.temperatureData;
    chartData.datasets[1].data = device.humidityData;
    myLineChart.update();
  }
  listOfDevices.addEventListener('change', OnSelectionChange, false);

  // When a web socket message arrives:
  // 1. Unpack it
  // 2. Validate it has date/time and temperature
  // 3. Find or create a cached device to hold the telemetry data
  // 4. Append the telemetry data
  // 5. Update the chart UI
  webSocket.onmessage = function onMessage(message) {
  try {
    const messageData = JSON.parse(message.data);
    console.log(messageData);

    if (!messageData.MessageDate) {
      return;
    }

    const { buzzer_triggered, heart_rate, AQI } = messageData.IotData;

    // find or add device to list of tracked devices
    let device = trackedDevices.findDevice(messageData.DeviceId);

    if (!device) {
      device = new DeviceData(messageData.DeviceId);
      trackedDevices.devices.push(device);
      const numDevices = trackedDevices.getDevicesCount();
      deviceCount.innerText = numDevices === 1 ? `${numDevices} device` : `${numDevices} devices`;

      const node = document.createElement('option');
      node.appendChild(document.createTextNode(messageData.DeviceId));
      listOfDevices.appendChild(node);

      if (needsAutoSelect) {
        needsAutoSelect = false;
        listOfDevices.selectedIndex = 0;
        OnSelectionChange();
      }
    }

    device.addData(messageData.MessageDate, buzzer_triggered, heart_rate, AQI);

    chartData.labels = device.timeData;
    chartData.datasets[0].data = device.buzzerData;
    chartData.datasets[1].data = device.heartRateData;
    chartData.datasets[2].data = device.aqiData;

    myLineChart.update();
  } catch (err) {
    console.error(err);
  }
};

});
