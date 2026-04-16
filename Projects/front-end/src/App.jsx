import { useState } from 'react'
import { useESP32 } from './hooks/useESP32'
import { ConnectionPanel } from './components/ConnectionPanel'
import { ProvisioningPanel } from './components/ProvisioningPanel'
import { SensorDisplay } from './components/SensorDisplay'
import { TemperatureHistory } from './components/TemperatureHistory'

/* ── Icons ──────────────────────────────────────────── */
function ChipIcon({ size = 18 }) {
  return (
    <svg width={size} height={size} viewBox="0 0 24 24" fill="none"
      stroke="currentColor" strokeWidth="1.75" strokeLinecap="round" strokeLinejoin="round">
      <rect x="7" y="7" width="10" height="10" rx="1.5" />
      <path d="M9 7V4M12 7V4M15 7V4" />
      <path d="M9 20v-3M12 20v-3M15 20v-3" />
      <path d="M7 9H4M7 12H4M7 15H4" />
      <path d="M20 9h-3M20 12h-3M20 15h-3" />
    </svg>
  )
}

function IconConnect() {
  return (
    <svg width="14" height="14" viewBox="0 0 24 24" fill="none"
      stroke="currentColor" strokeWidth="2.25" strokeLinecap="round" strokeLinejoin="round">
      <circle cx="12" cy="12" r="2" />
      <path d="M16.24 7.76a6 6 0 0 1 0 8.49M7.76 16.24a6 6 0 0 1 0-8.49" />
      <path d="M20.48 3.52a12 12 0 0 1 0 16.96M3.52 20.48a12 12 0 0 1 0-16.96" />
    </svg>
  )
}

function IconSetup() {
  return (
    <svg width="14" height="14" viewBox="0 0 24 24" fill="none"
      stroke="currentColor" strokeWidth="2.25" strokeLinecap="round" strokeLinejoin="round">
      <circle cx="12" cy="12" r="3" />
      <path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 0 1-2.83 2.83l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 0 1-4 0v-.09A1.65 1.65 0 0 0 9 19.4a1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 0 1-2.83-2.83l.06-.06A1.65 1.65 0 0 0 4.68 15a1.65 1.65 0 0 0-1.51-1H3a2 2 0 0 1 0-4h.09A1.65 1.65 0 0 0 4.6 9a1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 0 1 2.83-2.83l.06.06A1.65 1.65 0 0 0 9 4.68a1.65 1.65 0 0 0 1-1.51V3a2 2 0 0 1 4 0v.09a1.65 1.65 0 0 0 1 1.51 1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 0 1 2.83 2.83l-.06.06A1.65 1.65 0 0 0 19.4 9a1.65 1.65 0 0 0 1.51 1H21a2 2 0 0 1 0 4h-.09a1.65 1.65 0 0 0-1.51 1z" />
    </svg>
  )
}

function IconRealtime() {
  return (
    <svg width="14" height="14" viewBox="0 0 24 24" fill="none"
      stroke="currentColor" strokeWidth="2.25" strokeLinecap="round" strokeLinejoin="round">
      <polyline points="22 12 18 12 15 21 9 3 6 12 2 12" />
    </svg>
  )
}

function IconHistory() {
  return (
    <svg width="14" height="14" viewBox="0 0 24 24" fill="none"
      stroke="currentColor" strokeWidth="2.25" strokeLinecap="round" strokeLinejoin="round">
      <rect x="3" y="3" width="18" height="18" rx="2" />
      <path d="M8 7h8M8 12h8M8 17h5" />
    </svg>
  )
}

/* ── Status badge ───────────────────────────────────── */
const BADGE_CONFIG = {
  disconnected: { label: 'Offline',     bg: '#FDE8E6', color: '#D12B1E' },
  connecting:   { label: 'Conectando…', bg: '#FEF3C7', color: '#D97706' },
  connected:    { label: 'Online',      bg: '#DCFCE7', color: '#16A34A' },
  error:        { label: 'Erro',        bg: '#FDE8E6', color: '#D12B1E' },
}

function StatusBadge({ status }) {
  const c = BADGE_CONFIG[status]
  return (
    <span className="status-badge" style={{ background: c.bg, color: c.color }}>
      <span className="status-badge-dot" style={{ background: c.color }} />
      {c.label}
    </span>
  )
}

const PAGE_TITLE = {
  connect:   'Conexão',
  provision: 'Configurar dispositivo',
  realtime:  'Monitoramento',
  history:   'Histórico',
}

const FOOTER_META = {
  disconnected: { label: 'Desconectado',    color: 'rgba(255,255,255,.25)' },
  connecting:   { label: 'Conectando…',     color: '#D97706' },
  connected:    { label: 'Conectado',       color: '#16A34A' },
  error:        { label: 'Erro de conexão', color: '#D12B1E' },
}

/* ── App ────────────────────────────────────────────── */
export default function App() {
  const { status, data, connect, disconnect } = useESP32()
  const [sensor, setSensor] = useState('temperature')
  const [view, setView]     = useState('connect')

  const connected = status === 'connected'
  const footer    = FOOTER_META[status]

  // Chamado pelo ProvisioningPanel após obter o IP via serial
  function handleProvisioned(ip) {
    connect(`ws://${ip}:81`)
    setView('realtime')
  }

  return (
    <div className="app">
      {/* ── Sidebar ── */}
      <aside className="sidebar">
        <div className="sidebar-brand">
          <div className="brand-logo">
            <ChipIcon size={18} />
          </div>
          <div className="sidebar-brand-text">
            <h1>ESP32 Monitor</h1>
            <p>Coca-Cola FEMSA</p>
          </div>
        </div>

        <nav className="sidebar-nav">
          <button
            className={`nav-item ${view === 'connect' ? 'active' : ''}`}
            onClick={() => setView('connect')}
          >
            <span className="nav-icon"><IconConnect /></span>
            Conectar
            <span className={`conn-badge conn-badge--${status}`} />
          </button>

          <button
            className={`nav-item ${view === 'provision' ? 'active' : ''}`}
            onClick={() => setView('provision')}
          >
            <span className="nav-icon"><IconSetup /></span>
            Configurar dispositivo
          </button>

          <div className="nav-separator" />

          <button
            className={`nav-item ${view === 'realtime' ? 'active' : ''}`}
            onClick={() => setView('realtime')}
            disabled={!connected}
            title={!connected ? 'Conecte-se primeiro' : undefined}
          >
            <span className="nav-icon"><IconRealtime /></span>
            Monitor em tempo real
          </button>

          <button
            className={`nav-item ${view === 'history' ? 'active' : ''}`}
            onClick={() => setView('history')}
            disabled={!connected}
            title={!connected ? 'Conecte-se primeiro' : undefined}
          >
            <span className="nav-icon"><IconHistory /></span>
            Histórico de temperaturas
          </button>
        </nav>

        <div className="sidebar-footer">
          <span className="sidebar-footer-dot" style={{ background: footer.color }} />
          {footer.label}
        </div>
      </aside>

      {/* ── Main ── */}
      <main className="main-content">
        <div className="page-topbar">
          <span className="page-topbar-title">{PAGE_TITLE[view]}</span>
          <StatusBadge status={status} />
        </div>

        {view === 'connect' && (
          <ConnectionPanel
            status={status}
            onConnect={connect}
            onDisconnect={disconnect}
          />
        )}

        {view === 'provision' && (
          <ProvisioningPanel onProvisioned={handleProvisioned} />
        )}

        {view === 'realtime' && (
          <div className="realtime-view-wrapper">
            <div className="realtime-view">
              <div className="sensor-toggle">
                <button
                  className={sensor === 'temperature' ? 'active' : ''}
                  onClick={() => setSensor('temperature')}
                >
                  Temperatura
                </button>
                <button
                  className={sensor === 'pressure' ? 'active' : ''}
                  onClick={() => setSensor('pressure')}
                >
                  Pressão
                </button>
              </div>
              <SensorDisplay sensor={sensor} data={data} connected={connected} />
            </div>
          </div>
        )}

        {view === 'history' && (
          <div className="history-view">
            <TemperatureHistory />
          </div>
        )}
      </main>
    </div>
  )
}
