<template>
  <div class="title-bar" @mousedown="handleMouseDown">
    <div class="title-bar-drag-region"></div>
    <div class="title-bar-buttons">
      <button class="title-bar-button minimize" @click="handleMinimize" @mousedown.stop>
        <svg width="12" height="12" viewBox="0 0 12 12">
          <rect x="1" y="5.5" width="10" height="1" fill="currentColor"/>
        </svg>
      </button>
      <button class="title-bar-button close" @click="handleClose" @mousedown.stop>
        <svg width="12" height="12" viewBox="0 0 12 12">
          <path d="M1 1L11 11M11 1L1 11" stroke="currentColor" stroke-width="1.5" stroke-linecap="round"/>
        </svg>
      </button>
    </div>
  </div>
</template>

<script setup>
import bridge from '../services/bridge.js'

const handleMouseDown = (e) => {
  // Only start drag on left mouse button and not on buttons
  if (e.button === 0) {
    bridge.startWindowDrag()
  }
}

const handleMinimize = () => {
  bridge.minimizeWindow()
}

const handleClose = () => {
  bridge.closeWindow()
}
</script>

<style scoped>
.title-bar {
  position: absolute;
  top: 0;
  left: 0;
  right: 0;
  height: 32px;
  display: flex;
  justify-content: flex-end;
  align-items: center;
  z-index: 1000;
  -webkit-app-region: drag;
}

.title-bar-drag-region {
  flex: 1;
  height: 100%;
  cursor: default;
}

.title-bar-buttons {
  display: flex;
  height: 100%;
  -webkit-app-region: no-drag;
}

.title-bar-button {
  width: 46px;
  height: 100%;
  border: none;
  background: transparent;
  color: var(--text-secondary);
  cursor: pointer;
  display: flex;
  align-items: center;
  justify-content: center;
  transition: background-color 0.15s ease, color 0.15s ease;
}

.title-bar-button:hover {
  background-color: rgba(0, 0, 0, 0.1);
  color: var(--text-primary);
}

.title-bar-button.close:hover {
  background-color: #e81123;
  color: white;
}

.title-bar-button:active {
  background-color: rgba(0, 0, 0, 0.2);
}

.title-bar-button.close:active {
  background-color: #bf0f1d;
}

.title-bar-button:focus {
  outline: none;
}
</style>
