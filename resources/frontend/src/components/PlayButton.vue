<template>
  <button class="play-button" @click="handleClick">
    PLAY
  </button>
</template>

<script setup>
const emit = defineEmits(['click'])

const handleClick = () => {
  emit('click')
}
</script>

<style scoped>
.play-button {
  position: relative;
  padding: 1.5rem 6rem;
  font-size: 2rem;
  font-weight: 700;
  letter-spacing: 0.1em;
  color: white;
  background: var(--color-primary);
  border: none;
  border-radius: 0.5rem;
  cursor: pointer;
  transition: all 150ms ease-out;
  box-shadow:
    0 4px 6px rgba(0, 0, 0, 0.1),
    0 0 0 0 var(--color-primary-glow);
  overflow: hidden;
}

.play-button::before {
  content: '';
  position: absolute;
  top: 0;
  left: 0;
  right: 0;
  bottom: 0;
  background: linear-gradient(135deg, transparent 0%, rgba(255, 255, 255, 0.1) 100%);
  opacity: 0;
  transition: opacity 150ms ease-out;
}

.play-button:hover {
  background: var(--color-primary-hover);
  transform: scale(1.02);
  box-shadow:
    0 8px 16px rgba(0, 0, 0, 0.15),
    0 0 40px var(--color-primary-glow);
}

.play-button:hover::before {
  opacity: 1;
}

.play-button:active {
  transform: scale(0.98);
  box-shadow:
    0 2px 4px rgba(0, 0, 0, 0.1),
    0 0 20px var(--color-primary-glow);
}

.play-button:focus {
  outline: none;
  box-shadow:
    0 4px 6px rgba(0, 0, 0, 0.1),
    0 0 0 3px rgba(37, 99, 235, 0.3);
}
</style>
