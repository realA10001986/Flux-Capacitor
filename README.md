# Flux Capacitor

This [repository](https://fc.out-a-ti.me) holds the most current firmware for CircuitSetup's excellent [Flux Capacitor](https://circuitsetup.us/product/delorean-time-machine-flux-capacitor-fully-assembled/). The Flux Capacitor is a key component of the Delorean Time Machine.

You can buy a complete one or kits [here](https://circuitsetup.us/product-category/movie-props/).

Below depicted FC was built using CircuitSetup's [Control Board](https://circuitsetup.us/product/flux-capacitor-light-sound-kit/), [backing board](https://circuitsetup.us/product/flux-capacitor-backing-board/) and [window kit](https://circuitsetup.us/product/flux-capacitor-window-kit/). See [here](Hardware.md) for more information on the other parts used.

![My Flux Capacitor](img/myfc.jpg)
![My Flux Capacitor](img/myfc2.jpg)

| [![Watch the video](https://img.youtube.com/vi/BG8tXd8mnxQ/0.jpg)](https://youtu.be/BG8tXd8mnxQ?si=j7_hBTBNLE-TKOMw) |
|:--:|
| Click to watch the video |

The Flux Capacitor can be used stand-alone or in connection with CircuitSetup's [Time Circuits Display](https://circuitsetup.us/product/complete-time-circuits-display-kit/). If [built properly](Hardware.md), the Flux Capacitor is perfectly fit for mounting in your Delorean.

Features include
- movie-accurate default flux sequence, plus 9 alternative flux sequences
- optional [flux](#the-flux-sound) sound (4 modes)
- [Time Travel](#time-travel) sequence, triggered by button, [Time Circuits Display](https://circuitsetup.us/product/complete-time-circuits-display-kit/) (TCD) or via [Home Assistant](#home-assistant--mqtt)
- [IR remote controlled](#ir-remote-control); can learn keys from third-party remote
- [music player](#the-music-player): Play mp3 files located on an SD card
- advanced network-accessible [Web Portal](#the-web-portal) for <!--remote control and-->setup (http://flux.local)
- [wireless communication](#bttf-network-bttfn) with [Time Circuits Display](https://circuitsetup.us/product/complete-time-circuits-display-kit/); used for synchronized time travels, alarm, chase speed, night mode, fake power, remote control through TCD keypad and [remote controlling](#remote-controlling-the-tcds-keypad) the TCD keypad.
- [Home Assistant](#home-assistant--mqtt) (MQTT) support
- built-in OTA installer for firmware updates and audio files
- &#128007; &#129370; &#129370; &#127381;

>[The A10001986 repository](https://fc.out-a-ti.me) is the upstream source for CircuitSetup's releases. There are no differences between A10001986 and CircuitSetup releases of the same version.

For information on updating the firmware of your FC, see [here](#firmware-installation--firmware-update).

<!--
#### What's new in version 2.01?
- A new feature of the Web Portal named "[Dash Board](#the-dash-board)" for remote controlling the FC is introduced.
- Support for TCD "Dialogs" was added.
- The startup animation is now optional.
- More robost WiFi connect process when all props are powered on at the same time and in case of DHCP timeouts.
- Future firmware updates can be done through SD card, without WiFi.
-->

#### What's new in 2.00

- Re-arrange WiFi Configuration page for a better user experience
- BTTFN: "Hostname of TCD" now defaults to "timecircuits" instead of being empty. As a result, a factory-fresh FC now connects to a TCD in the network without any user configuration changes.
- IR command sequence ```*123456ok``` now only deletes FC-AP password, and ```*123457ok``` deletes static IP config. Both lead to a reboot if applicable.
- IR command sequence ```*397159ok```, when entered twice, resets all settings to factory defaults.
- New sound-pack (FC07)
- Sound-pack uploads are done through the top file selector, and no longer through the bottom one. The bottom one is for custom mp3 file upload only.
- **Future firmware updates may only consist of one single file instead of "main firmware" plus "sound-pack". Firmware updates will require an SD card. In order to update to versions beyond 2.00, version 2.00 must be installed first.**

## Initial Configuration

**Some key features of your FC require an SD card.** The first step is therefore to put a **good-quality** ("endurance", "industrial", "long life", ...) **empty microSD card into the card slot**. The SD card can, of course, carry your custom [sound](#sound-substitution) and [music](#the-music-player) files, but should otherwise be empty, and must be inserted before powering up the FC. It is not recognized if inserted while the FC is running. Furthermore, do not remove the SD card while the FC is powered.

>SD/SDHC/SDXC cards up to 32GB are supported. The card needs to be FAT32-formatted (not exFAT). Transcend, Sandisk Industrial and Ultra, Verbatim Premium and Samsung Pro Endurance SDHC cards usually work fine. Some SD cards might not be recognized due to off-specs initialization quirks. SDUC cards are not supported.

>Since the SD card on the control board is inaccessible after assembling the FC, I used a microSD extension (like [this one](https://www.amazon.com/Memory-Micro-SD-Female-Extension-Extender/dp/B09MS85FQ3/)), and mounted the slot through a hole in the bottom of my FC so that the SD card can be accessed at any time. See [here](Hardware.md).

The second step is to establish access to the FC's configuration website ("Web Portal") in order to configure your FC:

- Power up your FC and wait a few seconds.
- Connect your computer or handheld device to the WiFi network "FC-AP".
- Navigate your browser to http://flux.local or http://192.168.4.1 to enter the Web Portal.

### Connecting to a WiFi network

Your FC knows two ways of WiFi operation: Either it creates its own WiFi network or it connects to a pre-existing WiFi network.

As long as your FC is unconfigured, it creates its own WiFi network named "FC-AP". This mode of operation is called **"Access point mode"** or **"AP-mode"**. In this mode, computers/handhelds can connect to your FC in order to access the Web Portal, but ways of communication end right here. There is no inter-prop-communication ([BTTFN](#bttf-network-bttfn)) and no [HA/MQTT](#home-assistant--mqtt).
 
![APmode](img/apmode.png)

It is ok to leave it in AP-mode, predominantly if used stand-alone. To keep operating your FC in AP-mode, simply _do not configure_ a WiFi network connection as described below.

<details>
<summary>More...</summary>

>Please do not leave computers/handhelds permanently connected to the FC in AP-mode. These devices might think they are connected to the internet and therefore hammer the FC with DNS and HTTP requests which might lead to disruptions.

>If you wish for your device to remain in AP-mode, please select a suitable WiFi channel on the Web Portal's "WiFi Configuration" page. See [here](#-wifi-channel).

> In AP-mode, the FC can switch off WiFi to save power. See [here](#wifi-power-saving-features).

</details>

#### Home setup with a pre-existing local WiFi network

In this case, you can connect your FC to your home WiFi network. This allows for inter-prop-communication ([BTTFN](#bttf-network-bttfn)) and [HA/MQTT](#home-assistant--mqtt).

![STAmode-home](img/stamode-home.png)

Click on "WiFi Configuration" and either select a network from the top of the page or enter a WiFi network name (SSID), and enter your WiFi password. After saving the WiFi network settings, your FC reboots and tries to connect to your selected WiFi network. 

<details>
<summary>More...</summary>

>If there are several APs with identical SSID nearby, you can select a specific AP by its BSSID (AP's MAC address). You can either manually find out your AP's BSSID and enter it or have it filled out automatically: Click "Scan for networks", then "Show all APs". If you click on an AP, its BSSID will be copied into BSSID field in the form below. To see which AP is which, hover over the name to see its BSSID as a tooltip.

>Your FC requests an IP address via DHCP, unless you entered valid data in the fields for static IP addresses (IP, gateway, netmask, DNS). If the device is inaccessible as a result of incorrect static IPs, wait until it has completed its startup sequence, then type ````*123457ok``` on the IR remote; static IP data will be deleted and the device will return to DHCP after a reboot.

</details>

If the FC fails to connect, it falls back to AP-mode. You can trigger another connection attempt by entering ```*77ok``` on the IR remote control.

#### Places without a WiFi network

In this case and with no [Time Circuits Display](https://circuitsetup.us/product/complete-time-circuits-display-kit/) at hand, keep your FC operating in AP-mode.

If you have a TCD, you can connect your FC to the TCD's own WiFi network: 

![STAmode-car](img/stamode-car.png)

This setup is meant for cars, but suitable for any place with no WiFi network. See [here](#car-setup) for details.

After completing WiFi setup, your FC is ready for use; you can also continue configuring it to your personal preferences through the Web Portal.

## The Web Portal

The "Web Portal" is the FC's configuration web site. <!-- It features a Dash Board for remote control and provides pages to configure your FC. -->

| ![The Web Portal](img/cpm.png) |
|:--:| 
| *The Web Portal's main page* |

It can be accessed as follows:

#### If FC is in AP mode

- Connect your computer or handheld device to the WiFi network "FC-AP".
- Navigate your browser to http://flux.local or http://192.168.4.1 to enter the Web Portal.
- (For proper operation, please disconnect your computer or handheld from FC-AP when you are done with configuring your FC. These devices can cause high network traffic, resulting in severe performance penalties.)

#### If FC is connected to a WiFi network

- Connect your handheld/computer to the same (WiFi) network to which the FC is connected, and
- navigate your browser to http://flux.local  <details><summary>More...</summary>

  >Accessing the Web Portal through this address requires the operating system of your handheld/computer to support Bonjour/mDNS: Windows 10 version TH2     (1511) [other sources say 1703] and later, Android 13 and later; MacOS and iOS since the dawn of time.

  >If connecting to http://flux.local fails due to a name resolution error, you need to find out the FC's IP address: Type ```*90ok``` on the supplied remote control and listen, the IP address will be spoken out loud. Then, on your handheld or computer, navigate to http://a.b.c.d (a.b.c.d being the IP address as read out loud by the FC) in order to enter the Web Portal.</details>

In the main menu, click on "Settings" to configure your Flux Capacitor. 

| [<img src="img/cps-frag.png">](img/cp_setup.png) |
|:--:| 
| *Click for full screenshot* |

A full reference of the Web Portal is [here](#appendix-a-the-web-portal).

## Basic Operation

Well. It fluxes, ie the LEDs run a chase sequence. By default, this sequence matches the one in the movie in order and speed.

There are various options to control the Flux Capacitor:

- Audio volume: Controlled by either remote control or a knob (if you chose to install one).
- Chase speed: Controlled by either remote control or a knob (if you chose to install one).

For the options to trigger a time travel, see [here](#time-travel).

The main control device is the supplied IR remote control. If a TCD is connected through [BTTF-Network](#bttf-network-bttfn), the FC can also be controlled through the TCD's keypad.

### Powering down the FC

The FC sometimes writes data to either the internal flash memory or the SD card. These write operations should not be interrupted by a power loss.

In general, it is safe to power-down the FC when it is idle, after it has been fake-powered-down [through the TCD](#bttf-network-bttfn) or after a time travel sequence. 

Try to avoid powering down the FC
- when it is clearly busy (such as when copying or renaming audio files);
- within 15 seconds after changing settings (eg Flux mode, Flux level, box light level, volume, speed, IR lock, chase sequence, ...) through the IR remote control or the TCD keypad.

### IR Remote Control

Your FC kit includes an IR remote control. This remote works out-of-the-box and needs no setup. 

| ![Default IR remote control](img/irremote.jpg) |
|:--:| 
| *The FC's standard IR remote control* |

Control through the IR remote works through single-key presses and command sequences.
- Single key actions are triggered by pressing keys ```0```-```9```, ```Arrow up```, ```Arrow down```, ```Arrow left``` or ```Arrow right```.
- Command sequences are started by pressing ```*``` followed by a numerical code, and concluded by ```ok```. ```#``` aborts command sequence entry (for example, in case of mistyping).

Each time you press a key on the remote, an IR feedback LED will briefly light up. This LED is located in the center of the circuit board, next to the bright center LED.

Apart from the feedback LED, your FC will also show some feedback signals through its chase LEDs:
- By default, when initiating a command sequence by pressing ```*```, the FC will stop the chase and acknowledge each key pressed afterwards by lighting up another chase LED. This kind of feedback can be disabled using command sequence ```*63ok``` or in the Web Portal.
- By default, after executing a command, the FC will show a "success" signal. This kind of feedback can be disabled using command sequence ```*62ok``` or in the Web Portal.
- If a command was unsuccessful or not recognized, a "bad input" signal will be shown.

See [here](#appendix-b-led-signals) for a list of signals.

### IR Learning

Your FC can learn the codes of another IR remote control. In order to be compatible, that other remote control must use a carrier signal frequency of 38kHz (which is the most common frequency), send a unique and fixed code for each specific button, and send this code exactly once per key press. Some remote controls, especially ones for TVs, send keys repeatedly and/or send different codes alternately. Such remotes (or these specific keys) cannot be used.

> [!TIP]
> Usually, home entertainment IR remote controls send repeated codes when pressing the volume keys, and alternate codes for some number keys (in most cases 1 and 2) for using them for entering 2-digit channel numbers. If you have trouble finding a remote that works, a solution can be to use a programmable IR remote with a suitable layout, to program it with working codes from an existing IR remote (which keys those codes come from is unimportant, you can freely map them to keys on your programmable IR remote), and then have the FC learn the keys from said programmable IR remote. 

IR learning can be initiated by entering ```*987654ok``` on the standard IR remote.

>Alternatively, IR learning can be started by pressing and holding a connected [Time Travel](#time-travel) button for a few seconds (while the option **_TCD connected by wire_** in the Web Portal is unchecked).

When IR learning is started, the FC stops the chase and guides you through the process by announcing the key to press as well as signals through the chase LEDs. Each key is requested twice to sort out unsuitable remote controls. The process starts by the FC briefly lighting up all chase LEDs and announcing "0". At this point, press 0 on your IR remote control. The FC will acknowledge code reception by a [LED signal](#appendix-b-led-signals) and say "again". Now press 0 again. If the received IR codes match, the FC will proceed to the next key. If a key fails verification, ie if the codes sent on first and second key press don't match, the FC will abort and show an "error" signal.

Keys are requested in the following order:

```0``` - ```1``` - ```2``` - ```3``` - ```4``` - ```5``` - ```6``` - ```7``` - ```8``` - ```9``` - ```*``` - ```#``` - ```Arrow up``` - ```Arrow down``` - ```Arrow left``` - ```Arrow right``` - ```ok``` 

If your remote control lacks the ```*``` (starts command sequence) and ```#``` (aborts command sequence) keys, you can use any other key, of course. ```*``` could be eg. "menu" or "setup", ```#``` could be "exit" or "return".

If no key is pressed for 20 seconds, the learning process aborts (as does briefly pressing the Time Travel button): The keys already learned are forgotten and nothing is saved.

To make the FC forget a learned IR remote control, type ```*654321ok```.

### Locking IR Control

You can have your FC ignore IR commands from any IR remote control (be it the supplied one, be it one you had the FC learn) by entering ```*70ok```. After this sequence, the FC will ignore all IR commands until ```*70ok``` is entered again. The purpose of this function is to enable you to use the same remote for your FC and other props.

The status of the IR lock is saved 10 seconds after its last change, and is persistent across reboots.

In order to only disable the supplied IR remote control, check the option **_Disable supplied IR remote control_** in the [Web Portal](#-disable-supplied-ir-remote-control). In that case, any learned remote will still work.

### Remote Control Reference

<table>
    <tr>
     <td align="center" colspan="3">Single key actions<br>[Code on TCD keypad]</td>
    </tr>
    <tr>
     <td align="center"><code>1</code><br><a href="#additional-custom-sounds">Play "key1.mp3"</a><br>[<code>3001</code>]<br><br><br></td>
     <td align="center"><code>2</code><br><a href="#the-music-player">Music Player</a>: Previous track<br>[<code>3002</code>]<br><br><br></td>
     <td align="center"><code>3</code><br><a href="#additional-custom-sounds">Play "key3.mp3"</a><br>[<code>3003</code>]<br><br><br></td>
    </tr>
    <tr>
     <td align="center"><code>4</code><br><a href="#additional-custom-sounds">Play "key4.mp3"</a><br>[<code>3004</code>]<br><br><br></td>
     <td align="center"><code>5</code><br><a href="#the-music-player">Music Player</a>: Play/Stop<br>[<code>3005</code>]<br><br><br></td>
     <td align="center"><code>6</code><br><a href="#additional-custom-sounds">Play "key6.mp3"</a><br>[<code>3006</code>]<br><br><br></td>
    </tr>
    <tr>
     <td align="center"><code>7</code><br><a href="#additional-custom-sounds">Play "key7.mp3"</a><br>[<code>3007</code>]<br><br><br></td>
     <td align="center"><code>8</code><br><a href="#the-music-player">Music Player</a>: Next track<br>[<code>3008</code>]<br><br><br></td>
     <td align="center"><code>9</code><br><a href="#additional-custom-sounds">Play "key9.mp3"</a><br>[<code>3009</code>]<br>or<br>Trigger <a href="#-9-on-ir-remote-refills-plutonium-chamber">"Refill Plutonium chamber"</a></td>
    </tr>
    <tr>
     <td align="center"><code>*</code><br>Start command sequence</td>
     <td align="center"><code>0</code><br><a href="#time-travel">Time Travel</a></td>
     <td align="center"><code>#</code><br>Abort command sequence</td>
    </tr>
    <tr>
     <td align="center"></td>
     <td align="center"><code>&#8593;</code><br>Increase audio volume<br>(unless knob is enabled)</td>
     <td align="center"></td>
    </tr>
    <tr>
     <td align="center"><code>&#8592;</code><br>Decrease chase speed (*)</td>
     <td align="center"><code>ok</code><br>Execute command sequence</td>
     <td align="center"><code>&#8594;</code><br>Increase chase speed (*)</td>
    </tr>
    <tr>
     <td align="center"></td>
     <td align="center"><code>&#8595;</code><br>Decrease audio volume<br>(unless knob is enabled)</td>
     <td align="center"></td>
    </tr>
</table>

Numbers in brackets are the code to be entered on the TCD keypad if a TCD is connected through [BTTF-Network](#bttf-network-bttfn).

<table id='commandref'>
    <tr>
     <td align="center" colspan="3">Command sequences</td>
    </tr>
    <tr><td>Function</td><td>Code on remote</td><td>Code on TCD</td></tr>
    <tr>
     <td align="left">Select original chase sequence</td>
     <td align="left"><code>*10ok</code></td><td><code>3010</code></td>
    </tr>
    <tr>
     <td align="left">Select chase sequences 1-9</td>
     <td align="left"><code>*11ok</code> - <code>*19ok</code></td><td><code>3011</code>-<code>3019</code></td>
    </tr>
    <tr>
     <td align="left">Disable <a href="#the-flux-sound">flux sound</a></td>
     <td align="left"><code>*20ok</code></td><td><code>3020</code></td>
    </tr>
    <tr>
     <td align="left">Enable <a href="#the-flux-sound">flux sound</a></td>
     <td align="left"><code>*21ok</code></td><td><code>3021</code></td>
    </tr>
    <tr>
     <td align="left">Enable <a href="#the-flux-sound">flux sound</a>  (30 seconds)</td>
     <td align="left"><code>*22ok</code></td><td><code>3022</code></td>
    </tr>
    <tr>
     <td align="left">Enable <a href="#the-flux-sound">flux sound</a>  (60 seconds)</td>
     <td align="left"><code>*23ok</code></td><td><code>3023</code></td>
    </tr>
    <tr>
     <td align="left">Set relative flux volume level (0-3)</td>
     <td align="left"><code>*30ok</code> - <code>*33ok</code></td><td><code>3030</code>-<code>3033</code></td>
    </tr>
     <tr>
     <td align="left">Select audio volume level (00-20)</td>
     <td align="left"><code>*300ok</code> - <code>*320ok</code></td><td><code>3300</code>-<code>3320</code></td>
    </tr>
    <tr>
     <td align="left">Enable built-in volume knob</td>
     <td align="left"><code>*399ok</code></td><td><code>3399</code></td>
    </tr>
    <tr>
     <td align="left">Set minimum box light level (0-4)</td>
     <td align="left"><code>*400ok</code> - <code>*404ok</code></td><td><code>3400</code>-<code>3404</code></td>
    </tr>
    <tr>
     <td align="left"><a href="#the-music-player">Music Player</a>: Select music folder (0-9)</td>
     <td align="left"><code>*50ok</code> - <code>*59ok</code></td><td><code>3050</code>-<code>3059</code></td>
    </tr>
    <tr>
     <td align="left"><a href="#the-music-player">Music Player</a>: Shuffle off</td>
     <td align="left"><code>*222ok</code></td><td><code>3222</td>
    </tr>
    <tr>
     <td align="left"><a href="#the-music-player">Music Player</a>: Shuffle on</td>
     <td align="left"><code>*555ok</code></td><td><code>3555</code></td>
    </tr> 
    <tr>
     <td align="left"><a href="#the-music-player">Music Player</a>: Go to track 0</td>
     <td align="left"><code>*888ok</code></td><td><code>3888</code></td>
    </tr>
    <tr>
     <td align="left"><a href="#the-music-player">Music Player</a>: Go to track xxx</td>
     <td align="left"><code>*888xxxok</code></td><td><code>3888xxx</code></td>
    </tr>
    <tr>
     <td align="left">Play "<a href="#additional-custom-sounds">keyX.mp3</a>" (X=1-9)</td>
     <td align="left"><code>*501ok</code> - <code>*509ok</code></td><td><code>3501</code> - <code>3509</code></td>
    </tr>
    <tr>
     <td align="left">Enable/disable positive IR feedback</td>
     <td align="left"><code>*62ok</code></td><td><code>3062</code></td>
    </tr>
    <tr>
     <td align="left">Enable/disable IR command entry feedback</td>
     <td align="left"><code>*63ok</code></td><td><code>3063</code></td>
    </tr>
    <tr>
     <td align="left"><a href="#locking-ir-control">Disable/Enable</a> IR remote commands</td>
     <td align="left"><code>*70ok</code></td><td><code>3070</code></td>
    </tr>
    <tr>
     <td align="left"><a href="#wifi-power-saving-features">Re-enable WiFi</a> or re-try to <a href="#home-setup-with-a-pre-existing-local-wifi-network">connect to WiFi</a></td>
     <td align="left"><code>*77ok</code></td><td>-</td>
    </tr>
    <tr>
     <td align="left">Reset chase speed to default (*)</td>
     <td align="left"><code>*80ok</code></td><td><code>3080</code></td>
    </tr>
    <tr>
     <td align="left">Toggle usage of speed knob</td>
     <td align="left"><code>*81ok</code></td><td><code>3081</code></td>
    </tr>
    <tr>
     <td align="left">Say current IP address</td>
     <td align="left"><code>*90ok</code></td><td><code>3090</code></td>
    </tr>
    <tr>
     <td align="left">Enter <a href="#remote-controlling-the-tcds-keypad">TCD keypad remote control mode</a></td>
     <td align="left"><code>*95ok</code></td><td><code>3095</code></td>
    </tr>
    <tr>
     <td align="left">Quit <a href="#remote-controlling-the-tcds-keypad">TCD keypad remote control mode</a></td>
     <td align="left"><code>#</td><td><code>3097</code></td>
    </tr>
   <tr>
     <td align="left">Disable <a href='#car-setup'>car mode</a> (**)</td>
     <td align="left"><code>*990ok</code></td><td><code>3990</code></td>
    </tr>
    <tr>
     <td align="left">Enable <a href='#car-setup'>car mode</a> (**)</td>
     <td align="left"><code>*991ok</code></td><td><code>3991</code></td>
    </tr>
    <tr>
     <td align="left">Reboot the device (**)</td>
     <td align="left"><code>*64738ok</code></td><td><code>3064738</code></td>
    </tr>
    <tr>
     <td align="left">Toggle firmware update signals at power-up</td>
     <td align="left"><code>*53281ok</code></td><td><code>3053281</code></td>
    </tr>
      <tr>
     <td align="left">Delete FC-AP WiFi password (**)</td>
     <td align="left"><code>*123456ok</code></td><td><code>3123456</code></td>
    </tr>
      <tr>
     <td align="left">Delete static IP configuration (**)</td>
     <td align="left"><code>*123457ok</code></td><td><code>3123457</code></td>
    </tr>
    <tr>
     <td align="left">Start IR remote <a href="#ir-learning">learning process</a> (**)</td>
     <td align="left"><code>*987654ok</code></td><td><code>3987654</code></td>
    </tr>
    <tr>
     <td align="left">Forget learned IR remote control (**)</td>
     <td align="left"><code>*654321ok</code></td><td><code>3654321</code></td>
    </tr>
</table>

(*) Chase speed changes are not executed if a speed knob is active. If the FC receives and uses GPS/Rotary Encoder/Futaba Remote Control speed from a TCD, the selected chase speed corresponds to 0mph; the available range between the currently selected chase speed and the maximum chase speed is what is mapped to TCD/Remote-speeds from 0 to 88mph.

(**) Not supported through HA/MQTT [_INJECT_](#the-inject_x-command) command

[Here](CheatSheet.pdf) is a cheat sheet for printing or screen-use.

## The Flux Sound

The "flux" sound is an electrical-sounding, low volume background noise. By default, the FC does not play a "flux" sound. 

The flux sound can be permanently disabled, permanently enabled or enabled for 30 or 60 seconds

- upon triggering a time travel,
- after switching on the FC (real or fake power),
- after a BTTFN event that has impact on the FC (eg. changing speed through a rotary encoder on the TCD)

The different modes are selected in the [Web Portal](#appendix-a-the-web-portal) or by typing ```*20ok``` (disabled), ```*21ok``` (enabled), ```*22ok``` (enabled for 30 secs) or ```*23ok``` (enabled for 60 secs).

The flux sound's volume level, relative to general volume, can be adjusted in four levels by typing ```*30ok``` (lowest) to ```*33ok``` (highest). 

Both settings, mode and level, are saved 10 seconds after the last change (see also [here](#powering-down-the-fc)).

## Box Lighting

The FC features connectors for box lights, ie LEDs that light up the inside of the FC during the time travel sequence. Those should be installed, they are essential part of the time travel sequence. The kit from CircuitSetup contains suitable high-power LEDs for box lighting, and all four of those must be connected to the "Box LED" connectors. Their ideal location is in each corner, as close to the front (door) as possible.

In normal operation, those LEDs are off. You can, however, configure a minimum box light level to light up the box a little bit if you find it too dark. This level can be chosen out of five, by entering ```*400ok``` through ```*404ok```. This settings is saved 10 seconds after the last change (see also [here](#powering-down-the-fc)).

<details>
<summary>More...</summary>
  
> As an alternative to the included LEDs one could use four pieces of 3W High-Power KEYES LED modules and drive them via the GPIO14 connector. Since those draw quite much power, their power pins must be connected directly to the power supply (provided you drive your FC at 5V; otherwise you need to install a separate voltage converter from 12V to 5V; _do not grab the 5V from the Control Board, those LEDs draw too much power for the Control Board's power converter to handle._), and only the "PWD" input should be wired to the "IO14" pin of the "GPIO14" connector. If you use the GPIO14 connector for your box LEDs, check the [Use GPIO14 for Box Lights](#-use-gpio14-for-box-lights) option in the Web Portal.

</details>

## Time Travel

To travel through time, type ```0``` on the remote control. The Flux Capacitor will play its time travel sequence.

You can also connect an external Time Travel button to your FC; the button must connect "TT IN" ("GPIO" on earlier versions) to "3.3V" on the "Time Travel" connector. Pressing this button briefly will trigger a time travel.

Other ways of triggering a time travel are available if a [Time Circuits Display](#connecting-a-time-circuits-display) is connected.

## Sound Customization

### Sound substitution

The FC's built-in sound effects can be substituted by your own sound files stored on the SD card. These files will be played back directly from the SD card during operation, so the SD card has to remain in the slot.

Your replacements need to be put in the root (top-most) directory of the SD card, be in mp3 format (128kbps max) and named as follows:
- "flux.mp3". The standard flux sound, played continuously;
- "alarm.mp3". Played when the alarm sounds (triggered by a Time Circuits Display via BTTFN or MQTT);
- "volchg.mp3": Played when using the IR remote to change volume level

The following sounds are time-sync'd to display action. If you decide to substitute these with your own, be prepared to lose synchronicity:
- "travelstart.mp3". Played when a time travel starts.
- "timetravel.mp3". Played when re-entry of a time travel takes place.
- "startup.mp3". Played when the Flux Capacitor is connected to power and finished booting

### Additional Custom Sounds

The firmware supports some additional user-provided sound effects, which it will load from the SD card. If the respective file is present, it will be used. If that file is absent, no sound will be played.

- "key1.mp3" - "key9.mp3": Will be played through IR commands ```*501ok``` - ```*509ok``` or commands from [TCD](#commandref) and [HA/MQTT](#control-the-fc-via-mqtt). The respective "keyX.mp3" file will also be played if you press the ```1```/```3```/```4```/```6```/```7```/```9``` button on your remote.
- "user1.mp3", "user2.mp3": Played when the FC receives [MQTT commands](#home-assistant--mqtt) "USER1" and "USER2", respectively.

> The seemingly odd way of accessing keyX files through the IR remote is because of synchronicity with other props, especially the TCD and its keymap where the Music Player also occupies keys 2, 5, 8.

Those files are not provided here. You can use any mp3, with a bitrate of 128kpbs or less.

### Installing Custom & Replacement Audio Files

Replacements and custom sounds can either be uploaded through the Web Portal or copied to the SD card’s root folder using a computer.

Uploading through the Web Portal works like this: On the main menu, click "Update & Upload". Afterwards choose one or more mp3 files to upload using the _bottom_ file selector, and click "UPLOAD". The firmware will store the uploaded mp3 files on the SD card.

To delete a file from the SD card, upload a file whose name is prefixed with "delete-". For example: To delete "key3.mp3" from the SD card, upload a file named "delete-key3.mp3"; the file's contents does not matter, so it's easiest to use a newly created empty file. The firmware detects the "delete-" part and, instead of storing the uploaded file, it throws it away and deletes "key3.mp3" from the SD card.

For technical reasons, the FC must reboot after mp3 files are uploaded in this way.

The maximum bitrate for mp3 files is 128kbps. 

The uploaded files are stored to the root folder of the SD card, so this way of uploading cannot be used to upload music files for the Music Player. 

## The Music Player

The firmware contains a simple music player to play mp3 files located on the SD card. 

> [!NOTE]
> The maximum mp3 bitrate is __128kpbs__. The free [Adapter&#10548;](https://macroplant.com/adapter/audio-converter) tool can re-encode your mp3 files in batches.

To be recognized, your mp3 files need to be organized in music folders named *music0* through *music9*. The folder number is 0 by default, i.e. the player starts searching for music in folder *music0*. To select a different folder, issue command sequences ```*50ok``` through ```*59ok``` on the remote control.

The names of the audio files must only consist of three-digit numbers, starting at 000.mp3, in consecutive order. No numbers should be left out. Each folder can hold up to 1000 files (000.mp3-999.mp3). 

Since manually renaming mp3 files is somewhat cumbersome, the firmware can do this for you: Just copy your files with their original filenames to a music folder of your choice; when selecting that folder, the files will be sorted alphabetically and renamed according to the 3-digit name scheme. (If you want your tracks in a specific order, you must rename them, for instance by inserting a letter or number at the start.) The renaming process can take a while (11 minutes for 1000 files in bad cases). Mac users are advised to delete the ._ files from the SD before putting it back into the FC as this speeds up the process. While the renaming is in progress, the FC's chase LEDs show the fraction of files still left to be processed.

To add files to a music folder later, just copy them to the folder and delete the corresponding cache file "musicXc" (X being the folder number) located in the top-most folder. That way that the firmware knows that something has changed and will re-examine the folder. 

To start and stop music playback, press ```5``` on your remote. Pressing ```2``` jumps to the previous track, pressing ```8``` to the next one.

By default, the tracks are played in order, starting at 000.mp3, followed by 001.mp3 and so on. By entering ```*555ok```, you can switch to shuffle mode, in which the tracks are played in random order. Type ```*222ok``` to switch back to consecutive mode. Shuffle mode is saved and persistent.

Entering ```*888ok``` re-starts the player at track #000, and ```*888xxxok``` (xxx = three-digit number) jumps to track #xxx.

See [here](#remote-control-reference) for a list of controls of the music player.

While the music player is playing music, other sound effects are disabled/muted. Initiating a time travel stops the music player. The TCD-triggered alarm will sound as usual and stop the music player.

<!--
## The Dash Board

The Dash Board is a page on the Web Portal that allows controlling many of the FC's features, such as triggering a Time Travel, selecting the flux sound mode, controlling the chase sequence, and more. 

...Pic...

Remarks:
- A red "X" after clicking a button means a feature is unavailable at the time or the action failed.
- If you see a padlock and a "reload" symbol, the Dash Board is locked and you need to reload the page in order to unlock it. 
-->

## Connecting a Time Circuits Display

### BTTF-Network ("BTTFN")

The TCD can communicate with the FC wirelessly, via the built-in "**B**asic-**T**elematics-**T**ransmission-**F**ramework" over WiFi. It can send out information about a time travel and an alarm, and the FC queries the TCD for speed and some other data. Furthermore, the TCD's keypad can be used to remote-control the FC.

| [![Watch the video](https://img.youtube.com/vi/u9oTVXUIOXA/0.jpg)](https://youtu.be/u9oTVXUIOXA) |
|:--:|
| Click to watch the video |

BTTFN requires the props all to be connected to the same network, such as, for example, your home WiFi network, or the TCD acting as access point. BTTFN does not work over the Internet.

![STAmode-home](img/stamode-home.png)

<p>&nbsp;</p>

![STAmode-car](img/stamode-car.png)

<details>
<summary>More...</summary>
  
>The term "WiFi network" is used for both "WiFi network" and "ip subnet" here for simplicity reasons. However, for BTTFN communication, the devices must be on the same IP subnet, regardless of how they take part in it: They can be connected to different WiFi networks, if those WiFi networks are part of the same ip subnet.
</details>

To connect your FC to the TCD, just enter the TCD's hostname - usually "timecircuits" - in the **_Hostname of TCD_** field in the FC's Web Portal. On the TCD, no special configuration is required. 
  
Afterwards, the FC and the TCD can communicate wirelessly and 
- play time travel sequences in sync,
- both play an alarm-sequence when the TCD's alarm occurs,
- the FC can be remote controlled through the TCD's keypad (command codes ```3xxx```),
- the FC can remote control the TCD's keypad (see [below](#remote-controlling-the-tcds-keypad))
- the FC queries the TCD for speed (GPS, rotary encoder, Remote), if desired, to adapt its chase speed,
- the FC queries the TCD for fake power and night mode, in order to react accordingly if so configured,
- pressing ```0``` on the IR remote control or the FC's Time Travel button can trigger a synchronized Time Travel on all BTTFN-connected devices, just like if that Time Travel was triggered through the TCD.

#### Remote controlling the TCD's keypad

The FC can, through its IR remote control, remote control the TCD keypad. The TCD will react to pressing a key on the IR remote as if that key was pressed on the TCD keypad.

As a prerequisite, the TCD must be set to permit remote control. This is done on the TCD through keypad command ```995```.

To start TCD keypad remote control, type ```*95ok``` on the FC's IR remote control or issue keypad command ```3095``` on the TCD.

Keys ```0```-```9``` as well as ```ok``` (= ```ENTER``` on the TCD) on your IR remote control will now be registered by the TCD as key presses.

"Holding" a key on the TCD keypad is emulated by pressing ```*``` followed by the key, for instance ```*1``` to toggle the TCD alarm. ```*ok``` (= holding ```ENTER```) is only accepted by the TCD to stop the alarm, but not for entering the keypad menu.

Pressing ```#``` quits TCD keypad remote control mode, as does issuing command ```3097``` on the TCD or through HA/MQTT.

>Since the TCD itself can remote control every other compatible prop (3xxx = Flux Capacitor, 6xxx = SID, 7xxx = Futaba Remote Control, 8xxx = VSR, 9xxx = Dash Gauges), and the IR remote can emulate the TCD keypad, it can essentially remote control every other prop.

### Connecting a TCD by wire

>A wired connection only allows for synchronized time travel sequences, no other communication takes place. A wireless connection over BTTFN/WiFi is much more powerful and therefore recommended over a wired connection.

For a connection by wire, connect "GND" and "TT IN" (labeled "GPIO" on earlier boards) on the Flux Capacitor's "Time Travel" connector to the TCD like in the table below:

<table>
    <tr>
     <td align="center">Flux Capacitor</td>
     <td align="center">TCD with control board >=1.3</td>
     <td align="center">TCD with control board 1.2</td>
    </tr>
   <tr>
     <td align="center">GND of "Time Travel" connector</td>
     <td align="center">GND of "Time Travel" connector</td>
     <td align="center">GND of "IO14" connector</td>
    </tr>
    <tr>
     <td align="center">TT_IN of "Time Travel" connector</td>
     <td align="center">TT OUT of "Time Travel" connector</td>
     <td align="center">IO14 of "IO14" connector</td>
    </tr>
</table>

_Do not connect 3V3 to the TCD!_

Next, head to the Web Portal and set the option **_TCD connected by wire_**. On the TCD, the option [TT-OUT] _"signals Time Travel"_ must be checked.

<details>
<summary>More...</summary>
  
>You can connect both the TCD and a button to the TT connector. However, the button should not be pressed when the option **_TCD connected by wire_** is set, as it might yield unwanted results. Also, note that the button connects "TT IN" to "3_3V" (not "GND"!).

</details>

## Home Assistant / MQTT

By means of MQTT, the FC can be remote controlled through commands sent to **bttf/fc/cmd**.

The FC supports MQTT protocol versions 3.1.1 and 5.0.

### Control the FC via MQTT

The FC can be controlled through messages sent to topic **bttf/fc/cmd**. Supported commands are
- ```TIMETRAVEL```: Start a [time travel](#time-travel)
- ```FASTER```, ```SLOWER```: Make chase faster or slower. Only if speed knob is deactivated.
- ```RESETSPEED```: Reset chase speed to default. Only if speed knob is deactivated.
- ```CHASE_x```: x being 0-9, select chase pattern
- ```FLUX_OFF```: Disables the [flux sound](#the-flux-sound)
- ```FLUX_ON```: Enables the [flux sound](#the-flux-sound)
- ```FLUX_30```: Enables the [flux sound](#the-flux-sound) for 30 seconds
- ```FLUX_60```: Enables the [flux sound](#the-flux-sound) for 60 seconds
- ```MP_PLAY```: Starts the [Music Player](#the-music-player)
- ```MP_STOP```: Stops the [Music Player](#the-music-player)
- ```MP_NEXT```: Jump to next [Music Player](#the-music-player) track
- ```MP_PREV```: Jump to previous [Music Player](#the-music-player) track
- ```MP_SHUFFLE_ON```: Enables shuffle mode in [Music Player](#the-music-player)
- ```MP_SHUFFLE_OFF```: Disables shuffle mode in [Music Player](#the-music-player)
- ```MP_FOLDER_x```: x being 0-9, set folder number for [Music Player](#the-music-player)
- ```MP_REQSTATUS```: Publish current [music player status](#-publish-music-player-status-to-bttffcmpstatus) to bttf/fc/mpstatus
- ```VOLUME_UP```, ```VOLUME_DOWN```: Increase/decrease volume by a notch
- ```VOLUME_SET_x```: Set volume to x% (x=0-100)
- ```USER1```, ```USER2```: User commands, see [below](#user1-user2)
- ```PLAYKEY_x```: Play keyX.mp3 (from SD card), X being in the range from 1 to 9.
- ```STOPKEY```: Stop playback of keyX file. Does nothing if no keyX file is currently played back.
- ```INJECT_x```: See [below](#the-inject_x-command).

#### USER1, USER2

The FC features two user [chase-LED-signals](#appendix-b-led-signals) that can be triggered by commands ```USER1``` and ```USER2```. These signals can be accompanied by sound, if "user1.mp3" and/or "user2.mp3" are present on the SD card. This can be used freely, like for HA-integrated doorbells, actuators, etc. 

#### The INJECT_x command

This command allows remote control of the FC through HA/MQTT in the same way as through the TCD keypad by injecting commands into the FC's command queue (hence the name). Commands are listed [here](#commandref); nearly all are supported. For example:

To set volume level to 10 (```3310```), issue the following command: ```INJECT_3310```

To play "key2.mp3" (```3502```), issue ```INJECT_3502```

To select the 'music1' folder (```3051```), issue ```INJECT_3051```

### Setup

MQTT requires a "broker" such as [mosquitto](https://mosquitto.org/), [Cassandana](https://github.com/mtsoleimani/cassandana), [RabbitMQ](https://www.rabbitmq.com/), [Ejjaberd](https://www.ejabberd.im/), [HiveMQ](https://www.hivemq.com/) or [EMQX](https://www.emqx.com/), to name a few. For proper operation with low latency, running the broker on your local network is recommended.

![STAmode-mqtt](img/stamode-mqtt.png)

The broker's address needs to be configured in the Web Portal. It can be specified by either domain or IP (IP preferred). The default port is 1883. If a different port is to be used, append a ":" followed by the port number to the domain/IP, such as "192.168.1.5:1884". 

If your broker supports protocol version 3.1.1, stick with 3.1.1. Version 5.0 has no advantages, but more overhead.

If your broker does not allow anonymous logins, a username and password can be specified.

Limitations: TLS/SSL not supported; ".local" domains (MDNS, Bonjour) not supported; the machine running the broker must respond to PING (ICMP) echo requests. MQTT is disabled when your FC is operated in AP-mode or when connected to the TCD run in AP-Mode (TCD-AP).

## Car Setup

If your FC, along with a [Time Circuits Display](https://tcd.out-a-ti.me/), is mounted in a car or other places without a local WiFi network, the following network configuration is recommended:

![STAmode-car](img/stamode-car2.png)

This configuration can easily be achieved by putting both the TCD and the FC in *Car Mode*:

#### TCD

- Set **_Power save timer_** to 0 (zero) in the "AP-mode settings" section on the *WiFi Configuration* page
- Put your TCD in [*Car Mode*](https://tcd.out-a-ti.me/#car-mode) by issuing keypad command ```991```.

#### Flux Capacitor

One-time configuration steps:
- Enter the Web Portal on the FC, click on *Settings* and check that the hostname of the TCD (usually "timecircuits") is present in the  **_Hostname of TCD_** under *Wireless communication (BTTF-Network)* settings.
- Furthermore, on the *WiFi Configuration* page, check that the TCD's WiFi network name (SSID; usually "TCD-AP") and password (if the TCD is configured with a password) are present under *Car mode settings*.

If everything is in place, you can enable Car mode on the FC by typing ```*991ok``` on the remote. The FC will reboot and attempt to connect to the TCD's AP.

You can switch between your "normal" (home, iPhone, ..) WiFi connection and Car mode by entering ```*990ok``` or ```*991ok```, respectively.

To access the FC's Web Portal in Car mode, connect your handheld or computer to the TCD's WiFi network ("TCD-AP"), and direct your browser to http://flux.local.

  ><details><summary>If that fails...</summary>
  >If connecting to http://flux.local fails due to a name resolution error, go to the TCD's keypad menu, navigate to "BTTFN CLIENTS", and look for the FC's IP address there; then direct your browser to that IP by using the URL http://a.b.c.d (a-d being the IP address displayed on the TCD display)</details>

## WiFi Power Saving Features

The Web Portal offers an option for WiFi power saving for AP-mode (ie when the device acts as an access point). This option configures a timer after whose expiration WiFi is switched off; the device is no longer transmitting or receiving data over WiFi.

The timer can be set to 0 (which disables it; WiFi is never switched off; this is the default) or 10-99 minutes. 

After WiFi has been switched off due to timer expiration, it can be re-enabled by entering ```*77ok```, in which case the timers are restarted (ie WiFi is again switched off after timer expiration).

> This command is also used to trigger a re-connection attempt in case your configured WiFi network was not available when the FC was trying to connect, see [here](#home-setup-with-a-pre-existing-local-wifi-network).

## Firmware Installation / Firmware Update

<!--The firmware update process consists of uploading a file through the Web Portal. The following instructions apply if your FC is running 2.00 or later. If your current firmware version is below 2.00, please see [here]() on update instructions.

First, download the firmware file. It is contained in every [Release package](https://github.com/realA10001986/Flux-Capacitor/releases/latest) as an "Asset" and named 
- "**fluxcapacitor-Vx.xxx-XXXX.bin**" for A10001986 releases, 
- "**Flux_Capacitor_vX.YY.bin**" for CircuitSetup releases.

> [!TIP]
> If you want to update several props at a time, you can download all current firmwares from one place: https://all.out-a-ti.me

To update the firmware of your FC
- enter the [Web Portal](#the-web-portal),
- click on "Update & Upload",
- select the downloaded firmware file in the _top_ file selector, and
- click on *Update*.
-->
The firmware consists of two parts: The main firmware, and a sound-pack.

First, download main firmware and sound-pack. Both files are in every [Release package](https://github.com/realA10001986/Flux-Capacitor/releases/latest), and named
- "**fluxcapacitor-A10001986-Vx.xxx.bin**" for A10001986 releases, "**Flux_Capacitor_vX.YY.bin**" for CircuitSetup releases,
- "**FCA-FCxx.bin**" for A10001986 releases, "**FCA.bin**" for CircuitSetup releases.

> [!TIP]
> &#127381; If you want to update several props at a time, you can download all current firmwares from one place: https://all.out-a-ti.me

### Main firmware

To update the main firmware of your FC, 
- enter the [Web Portal](#the-web-portal),
- click on "Update & Upload",
- select the downloaded main firmware file in the _top_ file selector, and
- click on *Update*. 

<details>
<summary>Installing on a fresh ESP32...</summary>
If you are using a fresh ESP32, please go <a href="https://install.out-a-ti.me">here</a> and follow the instructions or - if you are a nerd and want to deal with source code, compilers'n'stuff - see <a href="https://github.com/realA10001986/Flux-Capacitor/blob/main/fluxcapacitor-A10001986/fluxcapacitor-A10001986.ino">fluxcapacitor-A10001986.ino</a> for detailed build and upload information.
</details>

### Sound-pack installation

After updating the main firmware, there will be a notification on the Web Portal (and the FC will show a respective [signal](#appendix-b-led-signals) at startup) when/if the sound-pack also needs to be updated. 

_Installing the sound-pack requires an [SD card](#initial-configuration)._

To update the sound-pack of your FC, 
- enter the [Web Portal](#the-web-portal),
- click on "Update & Upload",
- select the FCA-FCxx.bin file in the _top_ file selector, and
- click on *Update*. 

<details>
<summary>Alternative way</summary>
<br>
Alternatively, you can install the sound-pack the following way:
<ul>
<li>Using a computer, copy "FCA-FCxx.bin" to a FAT32 formatted SD card and rename it to "FCA.bin",</li>
<li>power down the Flux Capacitor,</li>
<li>insert this SD card into the slot and</li>
<li>power up the Flux Capacitor; the sound-pack will be installed automatically.</li>
</ul>
</details>

## Factory Reset

To reset your FC to factory default settings, issue command sequence ```*397159ok``` twice in a row. 

Since any configured WiFi connection is deleted as well, the FC will reboot in AP-mode.

---

## Appendix A: The Web Portal

### Main page
<!--
##### &#9193; Dash Board

This enters the [Dash Board](#the-dash-board).
-->

##### &#9193; WiFi Configuration

This leads to the [WiFi configuration page](#wifi-configuration)

##### &#9193; Settings

This leads to the [Settings page](#settings).

##### &#9193; HA/MQTT Settings

This leads to the [HomeAssistant/MQTT Settings page](#hamqtt-settings).

##### &#9193; Update & Upload

This leads to the firmware update and audio upload page.

See [here](#firmware-installation--firmware-update) for firmware update instructions.

This page is also for uploading [custom or replacement sound files](#installing-custom--replacement-audio-files) to the SD card:
- Select one or more mp3 file(s) in the _bottom_ file selector (max 16 files at a time) and
- click *Upload*.

---

### WiFi Configuration

Through this page you can either connect your FC to your local WiFi network or configure AP mode. 

#### <ins>Connecting to an existing WiFi network</ins>

To connect your FC to your WiFi network, all you need to do is either to click on one of the networks listed at the top or to enter a __Network name (SSID)__, and optionally a __password__ (WPAx). If there is no list displayed, click on "Scan for Networks".

If there are several APs with identical SSID nearby, the FC will connect to the first one it finds, which might not be the one with the strongest signal. It is therefore recommended to select the nearest/strongest AP by its BSSID (AP's MAC address, a unique identifier for a specific AP). You can either manually find out your AP's BSSID and enter it or have it filled out automatically: Click "Scan for networks", then "Show all APs". If you click on an AP, its BSSID will be copied into BSSID field in the form below. To see which AP is which, hover over the name to see its BSSID as a tooltip.

##### &#9193; Forget Saved WiFi Network

Checking this box (and clicking SAVE) deletes the currently saved WiFi network (SSID and password as well as static IP data) and reboots the device; it will restart in "access point" (AP) mode. See [here](#connecting-to-a-wifi-network).

##### &#9193; Static IP

By default, the FC requests an IP address via DHCP. However, you can also configure a static IP for the FC by entering the IP, netmask, gateway and DNS server. All four fields must be filled for a valid static IP configuration. If you want to stick to DHCP, leave those four fields empty.

##### &#9193; WiFi connection attempts

Number of times the firmware tries to reconnect to a WiFi network, before falling back to AP-mode. See [here](#connecting-to-a-wifi-network)

##### &#9193; Hostname

The device's hostname in the WiFi network. Defaults to 'flux'. This also is the domain name at which the Web Portal is accessible from a browser in the same local network. The URL of the Web Portal then is http://<i>hostname</i>.local (the default is http://flux.local)

If you have more than one FC in your local network, please give them unique hostnames.

_This setting applies to both AP-mode and when your FC is connected to a WiFi network._ 

##### &#9193; Car mode settings

In Car mode, the device connects to the TCD-AP as configured here instead of the WiFi network configured above. 

Enter your TCD's network name (usually "TCD-AP") in **_Network name (SSID) of TCD-AP_** and the TCD's AP password (if configured on the TCD) in **_Password for TCD-AP_**. 

The **_TCD-AP BSSID_** field is optional for you to fill out. The TCD displays its BSSID (unique access point identifier) on its *WiFi Configuration* page, so you could copy it into this field on your FC. If the _TCD-AP BSSID_ field is left empty, it will be filled out automatically upon the first successful connection to your TCD in Car Mode. This pairs your FC to your TCD and avoids connecting to other people's TCDs at meet-ups with other cars nearby.
> If you ever need to connect your FC to a different TCD (or, for instance, swap out your TCD's circuit board), this field needs to be cleared in order to pair your FC to the new TCD. Note that if the FC fails to connect to a BSSID-identified TCD, it will boot into [AP-Mode](#connecting-to-a-wifi-network) ("FC-AP").

If you want to enter Car mode immediately after saving your settings, check **_Enable car mode now_**. You can also later enable Car mode by typing ```*991ok``` on the remote. ```*990ok``` disables Car mode.

#### <ins>Settings for AP-mode</ins>

##### &#9193; Network name (SSID) appendix

By default, when your FC creates a WiFi network of its own ("AP-mode"), this network is named "FC-AP". In case you have multiple FCs in your vicinity, you can have a string appended to create a unique network name. If you, for instance, enter "-ABC" here, the WiFi network name will be "FC-AP-ABC". Characters A-Z, a-z, 0-9 and - are allowed.

##### &#9193; Password

By default, and if this field is empty, the FC's own WiFi network ("FC-AP") will be unprotected. If you want to protect your FC access point, enter your password here. It needs to be 8 characters in length and only characters A-Z, a-z, 0-9 and - are allowed.

If you forget this password and are thereby locked out of your FC, enter ```*123456ok``` on the IR remote control; this deletes the WiFi password and reboots your FC. Afterwards, the FC-AP access point will be unprotected.

##### &#9193; WiFi channel

Here you can select one out of 11 channels or have the FC choose a random channel for you. The default channel is 1. Preferred are channels 1, 6 and 11.

WiFI channel selection is key for a trouble-free operation. Disturbed WiFi communication can lead to disrupted sequences, packet loss, hanging or freezing props, and other problems. A good article on WiFi channel selection is [here](https://community.ui.com/questions/Choosing-the-right-Wifi-Channel-on-2-4Ghz-Why-Conventional-Wisdom-is-Wrong/ea2ffae0-8028-45fb-8fbf-60569c6d026d).

If a WiFi Scan was done (which can be triggered by clicking "Scan for Networks"), 

- a list of networks is displayed at the top of the page; click "Show All APs" to list all APs including their channel;
- a "proposed channel" is displayed near the "WiFi channel" drop-down, based on a rather simple heuristic. The banner is green when a channel is excellent, grey when it is impeded by overlapping channels, and when that banner is red operation in AP mode is not recommended due to channels all being used.

The channel proposition is based on all WiFi networks found; it does not take non-WiFi equipment (baby monitors, cordless phones, Bluetooth devices, microwave ovens, etc) into account.

##### &#9193; Power save timer

See [here](#wifi-power-saving-features).

---

### Settings

#### <ins>Basic settings</ins>

##### &#9193; Flux sound mode

Selects the "flux" sound mode. "Auto: xx secs" enables the flux sound for xx seconds after triggering a time travel, upon power-on, and then the TCD sends a respective signal through BTTFN.

Can be changed at any time by typing ```*20ok``` (off), ```*21ok``` (on), ```*22ok``` (Auto 30secs) or ```*23ok``` (Auto 60secs), or through the TCD's keypad. A change through IR remote or TCD is saved 10 seconds after the last change (see [here](#powering-down-the-fc)).

##### &#9193; Movie sequence for 7 lights

The original flux capacitor circuit was designed for 7 lights per light bar; however, only 6 lights were installed. So there is a visual gap in the movie sequence. This option allows choosing between the 7-lights sequence (with gap), and a 6-lights sequence (without gap). Defaults to enabled.

##### &#9193; Skip Box Light animation

Normally, the Box LEDs flash during the time travel sequence. If you prefer to instead have them constantly on during a time travel, check this option.

##### &#9193; Play time travel sounds

If other props are connected, they might bring their own time travel sound effects. In this case, you can uncheck this to disable the Flux Capacitor's own time travel sounds. 

This option only covers sounds played during time travel, not other sound effects.

##### &#9193; Play TCD-alarm sounds

If a TCD is connected via BTTFN or MQTT, the FC visually signals when the TCD's alarm sounds. If you want the FC to play an alarm sound, check this option.

##### &#9193; Show positive IR feedback

If this option is checked, the FC will show a signal through the chase LEDs upon a successful command sequence. 

This setting can also be toggled by ```*62ok```. This option has no impact on the small IR feedback LED in the center of the FC.

See [here](#appendix-b-led-signals) for all supported signals.

##### &#9193; Show IR command entry feedback

If this option is checked, the FC will, upon pressing ```*``` on the IR remote control, show command sequence entry progress by lighting up another chase LED on each key pressed. This setting can also be toggled by ```*63ok```.

##### &#9193; Screen saver timer

Enter the number of minutes until the Screen Saver should become active when the FC is idle.

The Screen Saver, when active, stops the flux sound and disables all LEDs, until 
- a key on the IR remote control is pressed; if IR is [locked](#locking-ir-control), only the ```#``` key deactivates the Screen Saver;
- the time travel button is briefly pressed (the first press when the screen saver is active will not trigger a time travel),
- on a connected TCD, a destination date is entered (only if TCD is wirelessly connected) or a time travel event is triggered (also when wired).

The music player will continue to run.

#### <ins>Settings for BTTFN communication</ins>

##### &#9193; Hostname of TCD

If you want to have your FC to communicate with a Time Circuits Display wirelessly ("BTTF-Network"), enter the TCD's hostname - usually 'timecircuits' - here. Although specifying the TCD's IP address is supported as well, the hostname is preferred because it makes your setup independent of the network environment.

##### &#9193; Adapt chase speed to TCD-provided speed

If this option is checked and your TCD is equipped with a GPS sensor or a rotary encoder, or a [Futaba Remote](https://remote.out-a-ti.me) is present, the FC will adapt its chase speed to current speed as transmitted by the TCD.

While the FC receives speed from the TCD, IR controls and MQTT commands for chase speed are not entirely ignored: They have no visual effect, but they are saved.

##### &#9193; Follow TCD fake power

If this option is checked, and your TCD is equipped with a fake power switch, the FC will also fake-power up/down. If fake power is off, no LED is active and the FC will ignore all input from buttons, knobs and the IR control.

##### &#9193; Follow TCD night-mode

If this option is checked, and your TCD goes into night mode, the FC will activate the Screen Saver with a very short timeout, and reduce its audio volume.

##### &#9193; '0' and button trigger BTTFN-wide Time Travel

If the FC is connected to a TCD through BTTFN, this option allows to trigger a synchronized time travel on all BTTFN-connected devices when pressing ```0``` on the IR remote control or pressing the Time Travel button, just as if the Time Travel was triggered by the TCD. If this option is unchecked, pressing ```0``` or the Time Travel button only triggers a Time Travel sequence on the FC.

##### &#9193; '9' on IR remote refills Plutonium chamber

This option determines the function of key ```9``` on the IR remote control: 

If unchecked, pressing ```9``` plays ["key9.mp3"](#additional-custom-sounds) on your SD card. This is the default.

If this option is checked, pressing ```9``` will issue a "Refill Plutonium Chamber" command for your [Dash Gauges](https://dg.out-a-ti.me). (Requires TCD firmware 3.27 or newer.)

#### <ins>Settings for wired connections</ins>

##### &#9193; TCD connected by wire

Check this if you have a Time Circuits Display connected to the FC by wire. Note that a wired connection only allows for synchronized time travel sequences, no other communication takes place.

While you can connect both a button and the TCD to the "time travel" connector on the FC, the button should not be pressed when this option is set, as it might yield unwanted effects.

Do NOT check this option if your TCD is connected wirelessly (BTTFN, MQTT).

##### &#9193; TCD signals Time Travel without 5s lead

Usually, the TCD signals a time travel with a 5 second lead, in order to give a prop a chance to play an acceleration sequence before the actual time travel takes place. Since this 5 second lead is unique to CircuitSetup props, and people sometimes want to connect third party props to the TCD, the TCD has the option of skipping this 5 second lead. If that is the case, and your Flux Capacitor is connected by wire, you need to set this option.

If your FC is connected wirelessly, this option has no effect.

#### <ins>Other settings</ins>

##### &#9193; Save secondary settings on SD

_Please leave this option checked. It is safe to have this option checked even with no SD card present._

If this is checked, some settings are stored on the SD card. This helps to minimize write operations to the internal flash memory and to prolong the lifetime of your FC. Apart from Flash Wear, there is another reason for using an SD card for settings: The FC needs to save data from time to time. Writing data to internal flash memory can cause delays of up to 1.5 seconds, which interrupt sound playback and have other undesired effects.

If you want copy settings from one SD card to another, do as follows:
- With the old SD card still in the slot, enter the Web Portal, turn off _Save secondary settings on SD_, and click "SAVE".
- After the FC has rebooted, power it down, and swap the SD card for your new one.
- Power-up the FC, enter the Web Portal, re-enable _Save secondary settings on SD_, and click "SAVE".

#### <ins>Hardware configuration settings</ins>

##### &#9193; Use 'GPIO14' for box lights

Normally, [box lights](#box-lighting) are connected to the "Box LED" connectors. Check this option if your box lights are instead connected to the "GPIO14" connector.

##### &#9193; Use speed knob by default

Check this if your FC has a pot for chasing speed selection and you want to use this pot. If this option is checked, commands regarding chasing speed from the remote control are ignored.

##### &#9193; Disable supplied IR remote control

Check this to disable the supplied remote control; the FC will only accept commands from a learned IR remote (if applicable). 

Note that this only disables the supplied remote, unlike [IR locking](#locking-ir-control), where IR commands from any known remote are ignored.

---

### HA/MQTT Settings

##### &#9193; Home Assistant support (MQTT)

If checked, the FC will connect to the broker (if configured) and send and receive messages via [MQTT](#home-assistant--mqtt)

##### &#9193; Broker IP[:port] or domain[:port]

The broker server address. Can be a domain (eg. "myhome.me") or an IP address (eg "192.168.1.5"). The default port is 1883. If a different port is to be used, it can be specified after the domain/IP and a colon ":", for example: "192.168.1.5:1884". Specifying the IP address is preferred over a domain since the DNS call adds to the network overhead. ".local" (MDNS) domains are not supported.

##### &#9193; Protocol version

The firmware supports MQTT 3.1.1 and 5.0. There is no difference in features, so there is no advantage in selecting 5.0. This was implemented only for brokers that do not support 3.1.1.

##### &#9193; User[:Password]

The username (and optionally the password) to be used when connecting to the broker. Can be left empty if the broker accepts anonymous logins.

##### &#9193; Publish Music Player status to bttf/fc/mpstatus

This option enables the Music Player's backchannel. The backchannel carries feedback and status information on the Music Player which can be used to comfortably remote-control the FC's Music Player through HomeAssistant/MQTT.

This option should be left unchecked if not used.

Backchannel data is sent to _bttf/fc/mpstatus_ on every change. It can also be triggered at any point by sending ```MP_REQSTATUS``` to _bttf/fc/cmd_.

The data published on the backchannel is a JSON object, containing the following keys:
- __S__: State. _Value_ can be "P" for playing, "I" for idle, and "O" for off/busy. In 'off' state, the FC does not take commands.
- __C__: Current track. _Value_ is an unsigned integer >= 0 as a string.
- __F__: First track. This tells the remote control where to start counting track numbers. _Value_ is always 0 (zero) as a string.
- __L__: Last track. This tells the remote control the last and highest possible track number. _Value_ is an unsigned integer >= 0 and <= 999 as a string.
- __V__: Volume. This is an integer as a string. If -1, volume control is unavailable. Otherwise 0-100.
- __SH__: Shuffle. This is an integer as a string, either "0" for 'off', or "1" for 'on'.

Example: ```{"S":"I","C":"1","V":"20","F":"0","L":"67","SH":"0"}```

The backchannel is used/required by the A10001986 [Lou's Cafe Jukebox](https://jb.out-a-ti.me).

<!--
## Appendix B: Firmware Updates for Old Versions

Prior to version 2.00, the firmware consisted of two parts: The main firmware and a sound-pack.

In order to update an FC with a firmware version below 2.00, these two files are provided in the install/split/ folder and named
- "**fluxcapacitor-FW-Vx.xxx-XXXX.bin**" and
- "**FCA-FCxx.bin**".

### Main firmware

To update the main firmware of your FC 
- enter the [Web Portal](#the-web-portal),
- click on "Update & Upload",
- select the downloaded main firmware file in the _top_ file selector, and
- click on *Update*. 

### Sound-pack

After updating the main firmware, the sound-pack needs to be uploaded.

_Installing/updating the sound-pack requires an [SD card](#initial-configuration)._

To update the sound-pack of your FC 
- enter the [Web Portal](#the-web-portal),
- click on "Update & Upload",
- select the FCA-FCxx.bin file in the _top_ file selector, and
- click on *Update*. 
-->

## Appendix B: LED signals

<table>
    <tr>
     <td align="left">&#9679; &#9679; &#9675; &#9675; &#9679; &#9679;</td>
     <td align="left">IR command sequence execution successful</td>
    </tr>
    <tr>
     <td align="left">&#9675; &#9679; &#9679; &#9679; &#9679; &#9675;<br>&#9679; &#9679; &#9679; &#9679; &#9679; &#9679;<br>&#9675; &#9679; &#9679; &#9679; &#9679; &#9675;</td>
     <td align="left">Bad/unsuccessful command sequence</td>
    </tr>
    <tr>
     <td align="left">&#9675; &#9679; &#9679; &#9679; &#9679; &#9679;<br>&#9679; &#9679; &#9679; &#9679; &#9679; &#9675;<br>&#8635;</td>
     <td align="left">Busy, please wait</td>
    </tr>
    <tr>
     <td align="left">&#9679; &#9679; &#9679; &#9679; &#9679; &#9675;<br>&#9679; &#9679; &#9679; &#9679; &#9679; &#9679;<br>&#9679; &#9679; &#9679; &#9679; &#9679; &#9675;<br>&#9679; &#9679; &#9679; &#9679; &#9679; &#9679;<br>&#9679; &#9679; &#9679; &#9679; &#9679; &#9675;</td>
     <td align="left">Error: Sound pack <a href="#sound-pack-installation">not installed</a> or outdated. Shown briefly at power-up.</td>
    </tr>
    <tr>
     <td align="left">&#9679; &#9679; &#9679; &#9679; &#9675; &#9675;<br>&#9679; &#9679; &#9679; &#9679; &#9679; &#9679;<br>&#8635;</td>
     <td align="left">Error: Sound pack installation error</td>
    </tr>
    <tr>
     <td align="left">&#9679; &#9679; &#9679; &#9675; &#9675; &#9675;<br>&#9675; &#9675; &#9675; &#9679; &#9679; &#9679;<br>&#8635;</td>
     <td align="left"><a href="#bttf-network-bttfn">Alarm</a> (from TCD via BTTFN/MQTT)</td>
    </tr>
    <tr>
     <td align="left">&#9675; &#9675; &#9675; &#9675; &#9675; &#9675;</td>
     <td align="left"><a href="#ir-learning">IR Learning</a>: Start</td>
    </tr>
    <tr>
     <td align="left">&#9675; &#9675; &#9679; &#9679; &#9675; &#9675;<br></td>
     <td align="left"><a href="#ir-learning">IR Learning</a>: Next</td>
    </tr>
    <tr>
     <td align="left">&#9679; &#9679; &#9675; &#9675; &#9679; &#9679;</td>
     <td align="left"><a href="#ir-learning">IR Learning</a>: Done</td>
    </tr>
    <tr>
     <td align="left">&#9675; &#9679; &#9679; &#9679; &#9679; &#9679;</td>
     <td align="left"><a href="#remote-controlling-the-tcds-keypad">TCD remote control mode</a> started</td>
    </tr>
    <tr>
     <td align="left">&#9675; &#9675; &#9679; &#9679; &#9679; &#9679;</td>
     <td align="left"><a href="#remote-controlling-the-tcds-keypad">TCD remote control mode</a> end</td>
    </tr>
    <tr>
     <td align="left">&#9679; &#9679; &#9679; &#9675; &#9679; &#9675;<br>&#9679; &#9679; &#9679; &#9679; &#9679; &#9679;<br>&#9679; &#9679; &#9679; &#9675; &#9679; &#9675;<br>&#9679; &#9679; &#9679; &#9679; &#9679; &#9679;<br>&#9679; &#9679; &#9679; &#9675; &#9679; &#9675;</td>
     <td align="left">No music files in currently selected <a href="#the-music-player">music folder</a></td>
    </tr>
    <tr>
     <td align="left">&#9675; &#9675; &#9675; &#9679; &#9679; &#9679;<br>&#9679; &#9679; &#9679; &#9679; &#9679; &#9679;<br>&#8635; 5x</td>
     <td align="left"><a href="#user1-user2">User signal 1</a></td>
    </tr>
    <tr>
     <td align="left"> &#9679; &#9679; &#9679; &#9675; &#9675; &#9675;<br>&#9679; &#9679; &#9679; &#9679; &#9679; &#9679;<br>&#8635; 5x</td>
     <td align="left"><a href="#user1-user2">User signal 2</a></td>
    </tr>
    <tr>
     <td align="left"> &#9679; &#9675; &#9679; &#9675; &#9679; &#9675;</td>
     <td align="left">Firmware update available. Shown briefly at power-up.</td>
    </tr>
</table>

---
_Text & images: (C) Thomas Winischhofer ("A10001986"). See LICENSE._ [Source](https://fc.out-a%2dti.me)  
_No generative AI or automated code-completion tools were used in the development of this project._   
_Other props: [Time Circuits Display](https://tcd.out-a%2dti.me) ... [SID](https://sid.out-a%2dti.me) ... [Dash Gauges](https://dg.out-a%2dti.me) ... [VSR](https://vsr.out-a%2dti.me) ... [Remote Control](https://remote.out-a%2dti.me) ... [TFC](https://tfc.out-a%2dti.me) ... [Jukebox](https://jb.out-a%2dti.me)_
 
