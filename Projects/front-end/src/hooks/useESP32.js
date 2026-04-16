import { useState, useEffect, useRef, useCallback } from 'react'

export function useESP32(url) {
  const [status, setStatus]   = useState('disconnected') // 'disconnected' | 'connecting' | 'connected' | 'error'
  const [data, setData]       = useState({ pressure: null, temperature: null })
  const wsRef                 = useRef(null)
  const shouldReconnect       = useRef(false)

  const connect = useCallback((wsUrl) => {
    if (wsRef.current) {
      shouldReconnect.current = false
      wsRef.current.close()
    }

    shouldReconnect.current = true
    setStatus('connecting')

    const ws = new WebSocket(wsUrl)
    wsRef.current = ws

    ws.onopen = () => setStatus('connected')

    ws.onmessage = (e) => {
      try {
        const parsed = JSON.parse(e.data)
        setData(parsed)
      } catch {
        // mensagem inválida — ignora
      }
    }

    ws.onerror = () => setStatus('error')

    ws.onclose = () => {
      setStatus('disconnected')
      setData({ pressure: null, temperature: null })
    }
  }, [])

  const disconnect = useCallback(() => {
    shouldReconnect.current = false
    wsRef.current?.close()
  }, [])

  useEffect(() => {
    if (url) connect(url)
    return () => {
      shouldReconnect.current = false
      wsRef.current?.close()
    }
  }, [])  // eslint-disable-line react-hooks/exhaustive-deps

  return { status, data, connect, disconnect }
}
