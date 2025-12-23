<template>
  <div class="update-container">
    <div v-if="checking" class="checking-state">
      <div class="spinner"></div>
      <p class="checking-text">Checking for updates...</p>
    </div>
    <div v-else class="progress-state">
      <div class="progress-info">
        <span class="file-name">{{ file }}</span>
        <span class="download-speed">{{ speed }}</span>
      </div>
      <div class="progress-bar-container">
        <div class="progress-bar" :style="{ width: percent + '%' }">
          <div class="shimmer"></div>
        </div>
      </div>
      <div class="progress-text">{{ percent }}%</div>
    </div>
  </div>
</template>

<script setup>
defineProps({
  file: {
    type: String,
    default: ''
  },
  percent: {
    type: Number,
    default: 0
  },
  speed: {
    type: String,
    default: ''
  },
  checking: {
    type: Boolean,
    default: false
  }
})
</script>

<style scoped>
.update-container {
  width: 100%;
  max-width: 600px;
  padding: 2rem;
}

.checking-state {
  display: flex;
  flex-direction: column;
  align-items: center;
  gap: 1.5rem;
}

.spinner {
  width: 48px;
  height: 48px;
  border: 4px solid var(--bg-primary);
  border-top-color: var(--color-primary);
  border-radius: 50%;
  animation: spin 1s linear infinite;
}

@keyframes spin {
  to { transform: rotate(360deg); }
}

.checking-text {
  font-size: 1.25rem;
  font-weight: 600;
  color: var(--text-primary);
  margin: 0;
}

.progress-state {
  display: flex;
  flex-direction: column;
  gap: 1rem;
}

.progress-info {
  display: flex;
  justify-content: space-between;
  align-items: center;
  margin-bottom: 0.5rem;
}

.file-name {
  font-size: 1rem;
  font-weight: 600;
  color: var(--text-primary);
  flex: 1;
  overflow: hidden;
  text-overflow: ellipsis;
  white-space: nowrap;
}

.download-speed {
  font-size: 0.875rem;
  font-weight: 500;
  color: var(--text-secondary);
  margin-left: 1rem;
}

.progress-bar-container {
  position: relative;
  width: 100%;
  height: 12px;
  background: var(--bg-primary);
  border-radius: 999px;
  overflow: hidden;
  box-shadow: inset 0 2px 4px rgba(0, 0, 0, 0.06);
}

.progress-bar {
  position: relative;
  height: 100%;
  background: linear-gradient(90deg, var(--color-primary) 0%, var(--color-primary-hover) 100%);
  border-radius: 999px;
  transition: width 300ms ease-out;
  overflow: hidden;
}

.shimmer {
  position: absolute;
  top: 0;
  left: 0;
  right: 0;
  bottom: 0;
  background: linear-gradient(
    90deg,
    transparent 0%,
    rgba(255, 255, 255, 0.3) 50%,
    transparent 100%
  );
  animation: shimmer 2s infinite;
}

@keyframes shimmer {
  0% { transform: translateX(-100%); }
  100% { transform: translateX(100%); }
}

.progress-text {
  text-align: center;
  font-size: 1rem;
  font-weight: 600;
  color: var(--text-primary);
  margin-top: 0.5rem;
}
</style>
