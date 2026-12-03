const compassSlider = document.getElementById('compassSlider'); // Get the compass slider element from the HTML page

// Check if the compassSlider element exists and reset it to 0
if (compassSlider) {
	const middleValue = 0;
	compassSlider.value = middleValue;	// Set slider to the middle position (0 degrees)
	updateCompass(middleValue);			// Set the compass value to initial value of 0	
}

// Function to update the compass display (show the current compass position)
function updateCompass(pos) {
	document.getElementById('compassValue').innerText = `${pos}°`;// Update the text value for compassValue when value is changing on page element with the current position and add "°" for degrees
}

// Function to send the current compass value to the server
function sendCompassValue(pos) {
	fetch(`/compass?value=${pos}`);		// Send the compass value to the server using a fetch request
	console.log("Compass value", pos);	// Log the compass value to the console for debugging
}

// Fucntion to give the desired direction 
function findDirection(dir) {
	fetch(`/find?direction=${dir}`);
    console.log(`find:${dir}`);
}

let northAngle = 0;

// Function used to set the desired north
function setNorth() {
	const slider = document.getElementById('compassSlider');
	const angle = Number(slider.value) || 0;
	northAngle = angle;

	fetch(`/setNorth?angle=${northAngle}`);
	console.log("setNorth:", northAngle);
}

// Function to send the desired speed
function sendSpeed(speed) {
	const input = document.getElementById('speedInput');
	let numericSpeed = Number(speed);

	if(Number.isNaN(numericSpeed)) {
		return;
	}

	numericSpeed = Math.round(numericSpeed);
	numericSpeed = Math.min(255, Math.max(0, numericSpeed));

	input.value = numericSpeed;
	fetch(`/speed?value=${numericSpeed}`);
	console.log("setSpeed:", numericSpeed);
}

// Functions for moving the motor forward and backward with specific distances
function forwards10() { move('forwards', 10); } 		// Calling move function with separated parameters
function forwards50() { move('forwards', 50); }		// Calling move function with separated parameters
function backwards10() { move('backwards', 10); }		// Calling move function with separated parameters
function backwards50() { move('backwards', 50); }	// Calling move function with separated parameters

// This is a general-purpose function that can handle different combinations of direction and distance
function move(dir, dis) { 
	fetch(`/${dir}${dis}`);			// Sends a request to the server with a URL constructed from the received direction and distance (e.g., /forwards5)
	console.log("Drive", dir, dis);	// Log the movement command to the console for debugging
}
