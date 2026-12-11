const emptyText = '未知'

const stateLabels = {
  failed: '失败',
  running: '运行中',
  success: '成功',
  succeeded: '成功',
  completed: '完成',
  pending: '等待中',
}

const errorCodeLabels = {
  executor_unavailable: '执行器不可用',
}

const isEmptyValue = (value) => value === null || value === undefined || value === '' || value === 'unknown'

const displayValue = (value) => isEmptyValue(value) ? emptyText : String(value)

const formatBoolean = (value, trueText, falseText) => {
  if (value === true || value === 1 || value === '1') return trueText
  if (value === false || value === 0 || value === '0') return falseText
  return emptyText
}

const formatPercent = (value) => typeof value === 'number' ? `${value.toFixed(2)}%` : emptyText

const formatBytes = (bytes) => {
  if (typeof bytes !== 'number') return emptyText

  const units = ['B', 'KB', 'MB', 'GB', 'TB']
  let size = bytes
  let unitIndex = 0

  while (size >= 1024 && unitIndex < units.length - 1) {
    size = size / 1024
    unitIndex++
  }

  return `${size.toFixed(2)} ${units[unitIndex]}`
}

const formatDuration = (seconds) => {
  if (typeof seconds !== 'number') return emptyText
  if (seconds <= 0) return '0秒'

  const days = Math.floor(seconds / 86400)
  const hours = Math.floor((seconds % 86400) / 3600)
  const minutes = Math.floor((seconds % 3600) / 60)
  const remainSeconds = Math.floor(seconds % 60)
  const parts = []

  if (days) parts.push(`${days}天`)
  if (hours) parts.push(`${hours}小时`)
  if (minutes) parts.push(`${minutes}分`)
  if (remainSeconds || parts.length === 0) parts.push(`${remainSeconds}秒`)

  return parts.join('')
}

const formatFrequency = (hz) => typeof hz === 'number' ? `${(hz / 1000000).toFixed(3)} MHz` : emptyText

const formatNumber = (value) => typeof value === 'number' ? String(value) : displayValue(value)

const formatOptionalNumber = (value) => isEmptyValue(value) ? '' : formatNumber(value)

const formatDbm = (value) => typeof value === 'number' ? `${value.toFixed(2)} dBm` : displayValue(value)

const averageNumbers = (values) => {
  const numbers = Array.isArray(values) ? values.filter(value => typeof value === 'number') : []
  if (numbers.length === 0) return null

  return numbers.reduce((sum, value) => sum + value, 0) / numbers.length
}

const formatLoadAverage = (loadAverage) => {
  if (!Array.isArray(loadAverage) || loadAverage.length === 0) return emptyText
  return loadAverage.map(item => typeof item === 'number' ? item.toFixed(2) : displayValue(item)).join(' / ')
}

const formatState = (state) => stateLabels[state] || displayValue(state)

const formatErrorCode = (errorCode) => {
  if (isEmptyValue(errorCode)) return emptyText
  const label = errorCodeLabels[errorCode]
  return label ? `${errorCode}（${label}）` : String(errorCode)
}

const getMemoryOrDiskText = (usedBytes, totalBytes, usedPercent) => {
  if (typeof usedBytes !== 'number' && typeof totalBytes !== 'number') return emptyText
  return `${formatBytes(usedBytes)} / ${formatBytes(totalBytes)} (${formatPercent(usedPercent)})`
}

const parseJsonObjects = (rawText) => {
  const text = String(rawText || '').trim()
  if (!text) return []

  try {
    const parsed = JSON.parse(text)
    return Array.isArray(parsed) ? parsed : [parsed]
  } catch (error) {
    const objects = []
    let depth = 0
    let start = -1
    let inString = false
    let escaped = false

    for (let index = 0; index < text.length; index++) {
      const char = text[index]

      if (inString) {
        if (escaped) {
          escaped = false
        } else if (char === '\\') {
          escaped = true
        } else if (char === '"') {
          inString = false
        }
        continue
      }

      if (char === '"') {
        inString = true
      } else if (char === '{') {
        if (depth === 0) start = index
        depth++
      } else if (char === '}') {
        depth--
        if (depth === 0 && start >= 0) {
          objects.push(JSON.parse(text.slice(start, index + 1)))
          start = -1
        }
      }
    }

    return objects
  }
}

const item = (label, value) => ({ label, value })

const section = (title, items) => ({ title, items: items.filter(row => row.value !== '') })

const buildAliveSections = (alive) => {
  if (!alive) return []

  return [
    section('网关信息', [
      item('通信协议版本', displayValue(alive.ver)),
      item('网口', String(alive.net ?? '').startsWith('usb') ? '4G' : '以太网'),
      item('RF状态', displayValue(alive.rfstatus)),
      item('GPS心跳', formatOptionalNumber(alive.status)),
      item('GPS搜星数量', formatOptionalNumber(alive.count)),
      item('GPS平均SNR', formatOptionalNumber(alive.avgsnr)),
    ]),
    section('系统资源', [
      item('系统运行时长', formatDuration(alive.system?.uptime_s)),
      item('内存', getMemoryOrDiskText(alive.system?.ram_used_bytes, alive.system?.ram_total_bytes, alive.system?.ram_used_percent)),
      item('磁盘', getMemoryOrDiskText(alive.system?.disk_used_bytes, alive.system?.disk_total_bytes, alive.system?.disk_used_percent)),
      item('负载', formatLoadAverage(alive.system?.load_avg)),
    ]),
    section('位置信息', [
      item('经度', displayValue(alive.lon)),
      item('纬度', displayValue(alive.lat)),
    ]),
    section('TK8710服务', [
      item('运行状态', formatBoolean(alive.tk8710_gw?.running, '运行中', '未运行')),
      item('运行时长', formatDuration(alive.tk8710_gw?.uptime_s)),
    ]),
  ]
}

const buildScanSection = (scanResult) => {
  if (!scanResult) return []

  return [section('扫频结果', [
    item('状态', formatState(scanResult.state)),
    item('错误码', scanResult.error_code),
    item('频率范围', `${formatFrequency(scanResult.start_freq_hz)} - ${formatFrequency(scanResult.end_freq_hz)}`),
    item('模式', displayValue(scanResult.mode)),
    item('扫频点数', formatOptionalNumber(scanResult.point_count)),
    item('天线数量', formatOptionalNumber(scanResult.antenna_count)),
    item('请求ID', displayValue(scanResult.request_id)),
  ])]
}

const buildScanPointColumns = (scanResult) => {
  const antennaCount = scanResult?.antenna_count
  const firstPointAntennaCount = scanResult?.points?.[0]?.noise_dbm?.length || 0
  const count = typeof antennaCount === 'number' ? antennaCount : firstPointAntennaCount

  const antennaColumns = Array.from({ length: count }, (value, index) => ({
    prop: `antenna${index + 1}`,
    label: `天线${index + 1}`,
  }))

  return count > 0 ? [{ prop: 'average', label: '均值' }, ...antennaColumns] : []
}

const buildScanPoints = (scanResult) => {
  if (!Array.isArray(scanResult?.points)) return []

  return scanResult.points.map(point => {
    const average = averageNumbers(point.noise_dbm)
    const row = {
      frequency: formatFrequency(point.freq_hz),
      average: formatDbm(average),
      averageValue: average,
    }
    if (Array.isArray(point.noise_dbm)) {
      point.noise_dbm.forEach((noise, index) => {
        row[`antenna${index + 1}`] = formatDbm(noise)
      })
    }
    return row
  }).sort((left, right) => {
    if (left.averageValue === null) return 1
    if (right.averageValue === null) return -1
    return left.averageValue - right.averageValue
  }).map(({ averageValue, ...row }) => row)
}

export const parseGatewayAliveDetail = (rawText) => {
  const raw = String(rawText || '').trim()

  try {
    const objects = parseJsonObjects(raw)
    const alive = objects.find(object => object.alive)?.alive
    const scanResult = objects.find(object => object.scan_result)?.scan_result

    if (!alive && !scanResult) {
      return { summary: [], sections: [], scanPointColumns: [], scanPoints: [], raw, parseError: '详情内容不是有效的 JSON' }
    }

    return {
      sections: [
        ...buildAliveSections(alive),
        ...buildScanSection(scanResult),
      ],
      scanPointColumns: buildScanPointColumns(scanResult),
      scanPoints: buildScanPoints(scanResult),
      raw,
      parseError: '',
    }
  } catch (error) {
    return { summary: [], sections: [], scanPointColumns: [], scanPoints: [], raw, parseError: '详情内容不是有效的 JSON' }
  }
}
