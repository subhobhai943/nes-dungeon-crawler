/**
 * JSNES Web Runner & Audio Harness for Shadows of the Labyrinth
 */

class NESRunner {
    constructor(canvasId) {
        this.canvas = document.getElementById(canvasId);
        this.ctx = this.canvas.getContext('2d');
        this.imageData = this.ctx.createImageData(256, 240);
        this.buf = new ArrayBuffer(this.imageData.data.length);
        this.buf8 = new Uint8ClampedArray(this.buf);
        this.buf32 = new Uint32Array(this.buf);

        // Audio Context
        this.audioCtx = null;
        this.audioNode = null;
        this.audioBufferSize = 2048;
        this.audioBuffer = [];
        this.isAudioEnabled = true;

        // Controller Buttons Mapping
        // 0: A, 1: B, 2: SELECT, 3: START, 4: UP, 5: DOWN, 6: LEFT, 7: RIGHT
        this.nes = new jsnes.NES({
            onFrame: (frameBuffer) => {
                let i = 0;
                for (let y = 0; y < 240; ++y) {
                    for (let x = 0; x < 256; ++x) {
                        this.buf32[i] = 0xFF000000 | frameBuffer[i];
                        i++;
                    }
                }
                this.imageData.data.set(this.buf8);
                this.ctx.putImageData(this.imageData, 0, 0);
            },
            onAudioSample: (left, right) => {
                if (!this.isAudioEnabled) return;
                this.audioBuffer.push((left + right) / 2.0);
            },
            sampleRate: 44100
        });

        this.isRunning = false;
        this.animationId = null;
        this.setupKeyboard();
        this.setupTouch();
    }

    initAudio() {
        if (!this.audioCtx) {
            const AudioContext = window.AudioContext || window.webkitAudioContext;
            this.audioCtx = new AudioContext({ sampleRate: 44100 });
            this.audioNode = this.audioCtx.createScriptProcessor(this.audioBufferSize, 0, 1);
            this.audioNode.onaudioprocess = (e) => {
                const output = e.outputBuffer.getChannelData(0);
                for (let i = 0; i < this.audioBufferSize; i++) {
                    output[i] = this.audioBuffer.length > 0 ? this.audioBuffer.shift() : 0;
                }
            };
            this.audioNode.connect(this.audioCtx.destination);
        }
        if (this.audioCtx.state === 'suspended') {
            this.audioCtx.resume();
        }
    }

    setupKeyboard() {
        const keyMap = {
            'ArrowUp': [1, jsnes.Controller.BUTTON_UP],
            'KeyW': [1, jsnes.Controller.BUTTON_UP],
            'ArrowDown': [1, jsnes.Controller.BUTTON_DOWN],
            'KeyS': [1, jsnes.Controller.BUTTON_DOWN],
            'ArrowLeft': [1, jsnes.Controller.BUTTON_LEFT],
            'KeyA': [1, jsnes.Controller.BUTTON_LEFT],
            'ArrowRight': [1, jsnes.Controller.BUTTON_RIGHT],
            'KeyD': [1, jsnes.Controller.BUTTON_RIGHT],
            'KeyZ': [1, jsnes.Controller.BUTTON_A],
            'KeyJ': [1, jsnes.Controller.BUTTON_A],
            'KeyX': [1, jsnes.Controller.BUTTON_B],
            'KeyK': [1, jsnes.Controller.BUTTON_B],
            'Enter': [1, jsnes.Controller.BUTTON_START],
            'Space': [1, jsnes.Controller.BUTTON_START],
            'ShiftRight': [1, jsnes.Controller.BUTTON_SELECT],
            'ShiftLeft': [1, jsnes.Controller.BUTTON_SELECT],
        };

        window.addEventListener('keydown', (e) => {
            this.initAudio();
            if (keyMap[e.code]) {
                const [player, btn] = keyMap[e.code];
                this.nes.buttonDown(player, btn);
                if (['ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight', 'Space'].includes(e.code)) {
                    e.preventDefault();
                }
            }
        });

        window.addEventListener('keyup', (e) => {
            if (keyMap[e.code]) {
                const [player, btn] = keyMap[e.code];
                this.nes.buttonUp(player, btn);
            }
        });
    }

    setupTouch() {
        const bindTouch = (elemId, player, btn) => {
            const el = document.getElementById(elemId);
            if (!el) return;
            const press = (e) => {
                e.preventDefault();
                this.initAudio();
                this.nes.buttonDown(player, btn);
            };
            const release = (e) => {
                e.preventDefault();
                this.nes.buttonUp(player, btn);
            };
            el.addEventListener('touchstart', press, { passive: false });
            el.addEventListener('touchend', release, { passive: false });
            el.addEventListener('mousedown', press);
            el.addEventListener('mouseup', release);
            el.addEventListener('mouseleave', release);
        };

        bindTouch('touch-up', 1, jsnes.Controller.BUTTON_UP);
        bindTouch('touch-down', 1, jsnes.Controller.BUTTON_DOWN);
        bindTouch('touch-left', 1, jsnes.Controller.BUTTON_LEFT);
        bindTouch('touch-right', 1, jsnes.Controller.BUTTON_RIGHT);
        bindTouch('touch-a', 1, jsnes.Controller.BUTTON_A);
        bindTouch('touch-b', 1, jsnes.Controller.BUTTON_B);
        bindTouch('touch-start', 1, jsnes.Controller.BUTTON_START);
        bindTouch('touch-select', 1, jsnes.Controller.BUTTON_SELECT);
    }

    pollGamepad() {
        const gamepads = navigator.getGamepads ? navigator.getGamepads() : [];
        if (!gamepads || !gamepads[0]) return;
        const gp = gamepads[0];

        // Standard Gamepad mapping: 0=A, 1=B, 8=Select, 9=Start, 12=Up, 13=Down, 14=Left, 15=Right
        const map = [
            [0, jsnes.Controller.BUTTON_A],
            [1, jsnes.Controller.BUTTON_B],
            [2, jsnes.Controller.BUTTON_B],
            [3, jsnes.Controller.BUTTON_A],
            [8, jsnes.Controller.BUTTON_SELECT],
            [9, jsnes.Controller.BUTTON_START],
            [12, jsnes.Controller.BUTTON_UP],
            [13, jsnes.Controller.BUTTON_DOWN],
            [14, jsnes.Controller.BUTTON_LEFT],
            [15, jsnes.Controller.BUTTON_RIGHT],
        ];

        for (const [gpBtn, nesBtn] of map) {
            if (gp.buttons[gpBtn] && gp.buttons[gpBtn].pressed) {
                this.nes.buttonDown(1, nesBtn);
            } else {
                this.nes.buttonUp(1, nesBtn);
            }
        }

        // Left Analog Stick
        if (gp.axes[0] < -0.4) this.nes.buttonDown(1, jsnes.Controller.BUTTON_LEFT);
        else if (gp.axes[0] > 0.4) this.nes.buttonDown(1, jsnes.Controller.BUTTON_RIGHT);
        if (gp.axes[1] < -0.4) this.nes.buttonDown(1, jsnes.Controller.BUTTON_UP);
        else if (gp.axes[1] > 0.4) this.nes.buttonDown(1, jsnes.Controller.BUTTON_DOWN);
    }

    async loadROM(url) {
        try {
            const resp = await fetch(url);
            if (!resp.ok) throw new Error(`HTTP ${resp.status} fetching ROM`);
            const arrayBuf = await resp.arrayBuffer();
            const bytes = new Uint8Array(arrayBuf);
            let binary = '';
            for (let i = 0; i < bytes.byteLength; i++) {
                binary += String.fromCharCode(bytes[i]);
            }
            this.nes.loadROM(binary);
            this.start();
            document.getElementById('status-text').textContent = 'Running (60 FPS)';
        } catch (e) {
            console.error('Failed to load ROM:', e);
            document.getElementById('status-text').textContent = 'Error loading ROM';
        }
    }

    start() {
        if (this.isRunning) return;
        this.isRunning = true;
        let lastTime = performance.now();
        const fpsInterval = 1000 / 60;

        const loop = (now) => {
            if (!this.isRunning) return;
            const elapsed = now - lastTime;
            if (elapsed >= fpsInterval) {
                lastTime = now - (elapsed % fpsInterval);
                this.pollGamepad();
                this.nes.frame();
            }
            this.animationId = requestAnimationFrame(loop);
        };
        this.animationId = requestAnimationFrame(loop);
    }

    stop() {
        this.isRunning = false;
        if (this.animationId) {
            cancelAnimationFrame(this.animationId);
            this.animationId = null;
        }
    }

    reset() {
        this.nes.reloadROM();
    }
}

// Global initialization
window.addEventListener('DOMContentLoaded', () => {
    const runner = new NESRunner('nes-canvas');
    runner.loadROM('/dungeon_crawler.nes');

    // Controls bindings
    document.getElementById('btn-reset')?.addEventListener('click', () => runner.reset());
    document.getElementById('btn-scanlines')?.addEventListener('click', () => {
        const bezel = document.querySelector('.screen-bezel');
        bezel.classList.toggle('scanlines-active');
    });

    document.getElementById('btn-sound')?.addEventListener('click', (e) => {
        runner.initAudio();
        runner.isAudioEnabled = !runner.isAudioEnabled;
        e.target.textContent = runner.isAudioEnabled ? '🔊 Audio ON' : '🔇 Audio Muted';
    });

    // Start audio on first user click anywhere
    window.addEventListener('click', () => runner.initAudio(), { once: true });
});
