import service from '@/utils/request'
import { ElMessage } from 'element-plus'

const handleFileError = (res, fileName) => {
  if (typeof (res.data) !== 'undefined') {
    if (res.data.type === 'application/json') {
      const reader = new FileReader()
      reader.onload = function() {
        const message = JSON.parse(reader.result).msg
        ElMessage({
          showClose: true,
          message: message,
          type: 'error'
        })
      }
      reader.readAsText(new Blob([res.data]))
    }
  } else {
    var downloadUrl = window.URL.createObjectURL(new Blob([res]))
    var a = document.createElement('a')
    a.style.display = 'none'
    a.href = downloadUrl
    a.download = fileName
    var event = new MouseEvent('click')
    a.dispatchEvent(event)
  }
}

export const addTerminal = (data) => {
  return service({
    url: '/terminal/add',
    method: 'post',
    data
  })
}

export const deleteTerminal = (data) => {
  return service({
    url: '/terminal/delete',
    method: 'delete',
    data
  })
}

export const updateTerminal = (data) => {
  return service({
    url: '/terminal/update',
    method: 'put',
    data
  })
}

export const getTerminal = (params) => {
  return service({
    url: '/terminal/list',
    method: 'get',
    params
  })
}

export const getTerminalByEui = (params) => {
  return service({
    url: '/terminal/get',
    method: 'get',
    params
  })
}

export const downlinkTerminal = (data) => {
  return service({
    url: '/terminal/downlink',
    method: 'post',
    data
  })
}

export const exportTerminal = (fileName, devType, tableData) => {
  service({
    url: '/terminal/export',
    method: 'post',
    data: {
      fileName: fileName,
      devType: devType,
      infoList: tableData
    },
    responseType: 'blob'
  }).then((res) => {
    handleFileError(res, fileName)
  })
}

export const templateTerminal = (fileName, devType) => {
  service({
    url: '/terminal/template',
    method: 'get',
    params: {
      fileName: fileName,
      devType: devType
    },
    responseType: 'blob'
  }).then((res) => {
    handleFileError(res, fileName)
  })
}
