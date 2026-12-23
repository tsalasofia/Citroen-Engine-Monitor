

<div align="center">
  <h1>Car Engine Monitor</h1>
  <h2>reads ECU info and displays</h2>
</div>

<hr />

<h2>OBD PROTOCOL AND CONNECTION TIME on CITROEN C2</h2>
<ul>
  <li><strong>name:</strong> <code>OBDBLE</code></li>
  <li><strong>Protocol:</strong> <code>ISO 14230-4 KWP</code></li>
  <li><strong>Initialization:</strong> 5-baud initialization</li>
  <li><strong>Communication speed:</strong> 10.4 kbaud</li>
  <li><strong>run live_ecu_display.ino (inside /experiment-4) to use finished code of this project</li>
</ul>

<hr />

<p>both components connect with BLE.</p>

<blockquote>
  <strong>!!! IMPORTANT !!!</strong><br />
  This project is specific to my case, change certain parts of code if necessary to run properly !!!<br />
  <code>FFF1</code> and <code>FFF2</code> are specific to the BLE service of my adapter (ELM327 v2.1). They aren't universal ELM327 characteristics.<br />
  You can confirm yours using an app like <strong>nRF Connect</strong>
</blockquote>

<hr />

<h3>wiring is :</h3>

<p>
  cig lighter usb from car into esp32, esp connected to lcd, esp connects to obd
</p>
