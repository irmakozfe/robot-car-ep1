const compassSlider = document.getElementById('compassSlider'); // Get the compass slider element from the HTML page

// Check if the compassSlider element exists and reset it to 0
if (compassSlider) {
	const middleValue = 0;
	compassSlider.value = middleValue;	// Set slider to the middle position (0 degrees)
	updateCompass(middleValue);			// Set the compass value to initial value of 0	
}

// Function to update the compass display (show the current compass position)
function updateCompass(pos) {
	document.getElementById('compassValue').innerText = `${pos}°`; // Update the text value for compassValue
}

// Function to send the current compass value to the server
function sendCompassValue(pos) {
	fetch(`/compass?value=${pos}`);		// Send the compass value to the server using a fetch request
	console.log("Compass value", pos);	// Log the compass value to the console for debugging
}

// Function to give the desired direction (North, East, South, West)
function findDirection(dir) {
	fetch(`/find?direction=${dir}`);
	console.log(`find:${dir}`);
}

let northAngle = 0;

// Function used to set the desired north
function setNorth() {
	const slider = document.getElementById('compassSlider');
	const angle = Number(slider.value) || 0;

	fetch(`/setNorth?angle=${angle}`);
	console.log("setNorth:", angle);
}

// Function to send and validate the desired speed (0 - 255)
function sendSpeed(speed) {
	const MIN_SPEED = 0;
	const MAX_SPEED = 255;

	if (speed === "") {
		return;
	}

	let numericSpeed = Number(speed);

	if (Number.isNaN(numericSpeed)) {
		return;
	}

	// Check upper limit
	if (numericSpeed > MAX_SPEED) {
		alert("Out of range");
		numericSpeed = MAX_SPEED;
	} 
	// Check lower limit
	else if (numericSpeed < MIN_SPEED) {
		alert("Out of range");
		numericSpeed = MIN_SPEED;
	}

	// Update the input box with the clamped value
	document.getElementById("speedInput").value = numericSpeed;

	// Send the valid speed value to the server
	fetch(`/speed?value=${numericSpeed}`);
	console.log("setSpeed:", numericSpeed);
}

// Functions for moving the motor forward and backward with specific distances
function forwards5() { move('forwards', 5); }
function forwards20() { move('forwards', 20); }
function backwards5() { move('backwards', 5); }
function backwards20() { move('backwards', 20); }

// General-purpose function for different combinations of direction and distance
function move(dir, dis) { 
	fetch(`/${dir}${dis}`);			// Sends a request to the server (e.g., /forwards5)
	console.log("Drive", dir, dis);	// Log the movement command to the console for debugging
}