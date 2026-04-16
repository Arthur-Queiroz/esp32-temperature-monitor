import { useState } from 'react'

function isValidIP(ip) {
  const t = ip.trim()
  if (!/^(\d{1,3}\.){3}\d{1,3}$/.test(t)) return false
  return t.split('.').every(n => Number(n) >= 0 && Number(n) <= 255)
}

function ChipHeroIcon() {
  return (
    <svg width="28" height="28" viewBox="0 0 24 24" fill="none"
      stroke="currentColor" strokeWidth="1.5" strokeLinecap="round" strokeLinejoin="round">
      <rect x="7" y="7" width="10" height="10" rx="1.5" />
      <path d="M9 7V4M12 7V4M15 7V4" />
      <path d="M9 20v-3M12 20v-3M15 20v-3" />
      <path d="M7 9H4M7 12H4M7 15H4" />
      <path d="M20 9h-3M20 12h-3M20 15h-3" />
    </svg>
  )
}

function InfoIcon() {
  return (
    <svg width="14" height="14" viewBox="0 0 24 24" fill="none"
      stroke="currentColor" strokeWidth="2" strokeLinecap="round" strokeLinejoin="round">
      <circle cx="12" cy="12" r="10" />
      <path d="M12 16v-4M12 8h.01" />
    </svg>
  )
}

function ShieldIcon() {
  return (
    <svg width="13" height="13" viewBox="0 0 24 24" fill="none"
      stroke="currentColor" strokeWidth="2" strokeLinecap="round" strokeLinejoin="round">
      <path d="M12 22s8-4 8-10V5l-8-3-8 3v7c0 6 8 10 8 10z" />
    </svg>
  )
}

function ZapIcon() {
  return (
    <svg width="13" height="13" viewBox="0 0 24 24" fill="none"
      stroke="currentColor" strokeWidth="2" strokeLinecap="round" strokeLinejoin="round">
      <polygon points="13 2 3 14 12 14 11 22 21 10 12 10 13 2" />
    </svg>
  )
}

export function ConnectionPanel({ status, onConnect, onDisconnect }) {
  const [ip, setIp] = useState('')

  const isConnected  = status === 'connected'
  const isConnecting = status === 'connecting'
  const ipDirty      = ip.trim().length > 0
  const ipValid      = isValidIP(ip)

  function handleSubmit(e) {
    e.preventDefault()
    if (ipValid) onConnect(`ws://${ip.trim()}:81`)
  }

  if (isConnected) {
    return (
      <div className="connect-view">
        <div className="connect-hero">
          <div className="connect-hero-icon" style={{ background: '#DCFCE7', color: '#16A34A' }}>
            <ChipHeroIcon />
          </div>
          <h2>Dispositivo conectado</h2>
          <p>Navegue pelo menu lateral para acessar o monitor ou o histórico de temperaturas.</p>
        </div>

        <div className="connected-card">
          <span className="connected-ip-pill">{ip || '—'}</span>
          <p className="connected-hint">WebSocket ativo na porta 81</p>
          <button className="btn-outline" onClick={onDisconnect}>
            Desconectar
          </button>
        </div>
      </div>
    )
  }

  return (
    <div className="connect-view">
      <div className="connect-hero">
        <div className="connect-hero-icon">
          <ChipHeroIcon />
        </div>
        <h2>Conectar ao ESP32</h2>
        <p>Insira o endereço IP do dispositivo na sua rede local para iniciar o monitoramento.</p>
      </div>

      <div className="connection-card">
        <div>
          <label className="field-label">Endereço IP</label>
          <form onSubmit={handleSubmit} className="connect-form">
            <input
              type="text"
              placeholder="192.168.1.42"
              value={ip}
              onChange={(e) => setIp(e.target.value)}
              disabled={isConnecting}
              className={ipDirty ? (ipValid ? 'valid' : 'invalid') : ''}
              autoComplete="off"
              spellCheck={false}
            />
            <button type="submit" disabled={isConnecting || !ipValid}>
              {isConnecting ? <span className="spinner" /> : 'Conectar'}
            </button>
          </form>
          {ipDirty && !ipValid && (
            <p className="input-error" style={{ marginTop: '0.375rem' }}>
              Formato inválido — use 192.168.x.x
            </p>
          )}
        </div>

        <div className="connect-tip">
          <span className="connect-tip-icon"><InfoIcon /></span>
          Encontre o IP no Serial Monitor da Arduino IDE ou na lista de dispositivos do seu roteador.
        </div>
      </div>

      <div className="connect-features">
        <span className="feature-badge">
          <ShieldIcon /> Conexão local
        </span>
        <span className="feature-badge">
          <ZapIcon /> Leitura em tempo real
        </span>
      </div>
    </div>
  )
}
