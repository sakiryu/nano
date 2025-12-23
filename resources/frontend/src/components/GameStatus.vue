<template>
  <div class="game-status-container">
    <div class="status-indicator">
      <div class="pulse-dot"></div>
      <p class="status-text">Game is currently running</p>
    </div>
    <button class="restart-button" @click="handleRestart">
      Restart Game
    </button>
  </div>
</template>

<script setup>
const emit = defineEmits(['restart'])

const handleRestart = () => {
  emit('restart')
}
</script>

<style scoped>
.game-status-container {
  display: flex;
  flex-direction: column;
  align-items: center;
  gap: 2rem;
  padding: 2rem;
}

.status-indicator {
  display: flex;
  align-items: center;
  gap: 1rem;
}

.pulse-dot {
  width: 12px;
  height: 12px;
  background: var(--color-primary);
  border-radius: 50%;
  animation: pulse 2s ease-in-out infinite;
  box-shadow: 0 0 0 0 var(--color-primary-glow);
}

@keyframes pulse {
  0%, 100% {
    transform: scale(1);
    box-shadow: 0 0 0 0 var(--color-primary-glow);
  }
  50% {
    transform: scale(1.1);
    box-shadow: 0 0 0 8px transparent;
  }
}

.status-text {
  font-size: 1.25rem;
  font-weight: 600;
  color: var(--text-primary);
  margin: 0;
}

.restart-button {
  padding: 0.875rem 2.5rem;
  font-size: 1rem;
  font-weight: 600;
  letter-spacing: 0.025em;
  color: var(--color-primary);
  background: white;
  border: 2px solid var(--color-primary);
  border-radius: 0.375rem;
  cursor: pointer;
  transition: all 150ms ease-out;
}

.restart-button:hover {
  background: var(--color-primary);
  color: white;
  transform: translateY(-2px);
  box-shadow: 0 4px 12px rgba(37, 99, 235, 0.25);
}

.restart-button:active {
  transform: translateY(0);
  box-shadow: 0 2px 4px rgba(37, 99, 235, 0.15);
}

.restart-button:focus {
  outline: none;
  box-shadow: 0 0 0 3px rgba(37, 99, 235, 0.3);
}
</style>
