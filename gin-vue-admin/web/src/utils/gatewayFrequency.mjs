const freqMajorBaseMap = {
  1: 470300000,
  2: 472800000,
  3: 470800000,
  4: 473300000,
  5: 471300000,
  6: 473800000,
  7: 471800000,
  8: 474300000,
  9: 472300000,
  10: 474800000,
}

export const getGatewayFrequency = (freqMajor, freqMinor = 1) => {
  const major = Number(freqMajor)
  const minor = Number(freqMinor)
  const baseFrequency = freqMajorBaseMap[major] || freqMajorBaseMap[10]

  return baseFrequency + (minor - 1) * 5000000
}

export const buildFreqMajorOptions = (freqMinor = 1) => Object.keys(freqMajorBaseMap).map(key => {
  const value = Number(key)
  return {
    label: `${value}(${getGatewayFrequency(value, freqMinor)})`,
    value,
  }
})

export const buildFreqMinorOptions = (freqMajor) => Array.from({ length: 8 }, (item, index) => {
  const value = index + 1
  return {
    label: `${value}(${getGatewayFrequency(freqMajor, value)})`,
    value,
  }
})
