<template>
  <div class="launcher-container">
    <TitleBar />
    <div class="background-overlay"></div>
    <div class="content">
      <div class="logo-section">
        <h1 class="game-title">NANO</h1>
      </div>

      <div class="main-section">
        <UpdateProgress
          v-if="state === 'checking' || state === 'updating'"
          :file="file"
          :percent="percent"
          :speed="speed"
          :checking="state === 'checking'"
        />

        <PlayButton
          v-if="state === 'ready'"
          @click="handlePlay"
        />

        <GameStatus
          v-if="state === 'running'"
          @restart="handleRestart"
        />
      </div>
    </div>
  </div>
</template>

<script setup>
import { ref, onMounted } from 'vue'
import bridge from './services/bridge.js'
import TitleBar from './components/TitleBar.vue'
import PlayButton from './components/PlayButton.vue'
import UpdateProgress from './components/UpdateProgress.vue'
import GameStatus from './components/GameStatus.vue'

// Reactive state
const state = ref('checking')
const file = ref('')
const percent = ref(0)
const speed = ref('')

// Event handlers
const handlePlay = () => {
  console.log('Play button clicked')
  bridge.requestLaunch()
}

const handleRestart = () => {
  console.log('Restart button clicked')
  bridge.requestRestart()
}

// Set up bridge callbacks
onMounted(() => {
  console.log('App mounted, bridge ready:', bridge)

  bridge.onStateChanged((newState) => {
    console.log('State changed:', newState)
    state.value = newState
  })

  bridge.onUpdateProgress((progress) => {
    console.log('Update progress:', progress)
    file.value = progress.file || ''
    percent.value = progress.percent || 0
    speed.value = progress.speed || ''
  })

  bridge.onGameExited(() => {
    console.log('Game exited')
    state.value = 'ready'
  })
})
</script>

<style>
/* CSS Variables */
:root {
  --bg-primary: #f0f4f8;
  --bg-overlay: rgba(255, 255, 255, 0.85);
  --color-primary: #2563eb;
  --color-primary-hover: #1d4ed8;
  --color-primary-glow: rgba(37, 99, 235, 0.4);
  --text-primary: #1e293b;
  --text-secondary: #64748b;
}

* {
  margin: 0;
  padding: 0;
  box-sizing: border-box;
}

body {
  font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, Oxygen, Ubuntu, Cantarell, sans-serif;
  -webkit-font-smoothing: antialiased;
  user-select: none;
  -webkit-user-select: none;
  cursor: default;
  background-color: var(--bg-primary);
  background-image: url('/topography.png');
  background-size: auto;
  background-repeat: repeat;
}
</style>

<style scoped>
.launcher-container {
  position: relative;
  display: flex;
  align-items: center;
  justify-content: center;
  min-height: 100vh;
  overflow: hidden;
}

.background-overlay {
  position: absolute;
  top: 0;
  left: 0;
  right: 0;
  bottom: 0;
  /* background: var(--bg-overlay);
  backdrop-filter: blur(4px); */
  z-index: 1;
}

.content {
  position: relative;
  z-index: 2;
  display: flex;
  flex-direction: column;
  align-items: center;
  gap: 4rem;
  width: 100%;
  max-width: 1200px;
  padding: 2rem;
  animation: fadeIn 300ms ease-out;
}

@keyframes fadeIn {
  from {
    opacity: 0;
    transform: translateY(20px);
  }
  to {
    opacity: 1;
    transform: translateY(0);
  }
}

.logo-section {
  text-align: center;
}

.game-title {
  font-size: 5rem;
  font-weight: 900;
  letter-spacing: 0.2em;
  color: var(--color-primary);
  text-shadow: 0 4px 12px rgba(37, 99, 235, 0.3);
  margin: 0;
  animation: slideDown 300ms ease-out;
}

@keyframes slideDown {
  from {
    opacity: 0;
    transform: translateY(-30px);
  }
  to {
    opacity: 1;
    transform: translateY(0);
  }
}

.main-section {
  width: 100%;
  display: flex;
  justify-content: center;
  align-items: center;
  min-height: 200px;
  animation: slideUp 300ms ease-out;
  animation-delay: 150ms;
  animation-fill-mode: both;
}

@keyframes slideUp {
  from {
    opacity: 0;
    transform: translateY(30px);
  }
  to {
    opacity: 1;
    transform: translateY(0);
  }
}
</style>
