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

export const getUplink = (params) => {
  return service({
    url: '/uplink/list',
    method: 'get',
    params
  })
}

export const exportUplink = (tableData, fileName) => {
  service({
    url: '/uplink/export',
    method: 'post',
    data: {
      fileName: fileName,
      infoList: tableData
    },
    responseType: 'blob'
  }).then((res) => {
    handleFileError(res, fileName)
  })
}

export const exportAllUplink = (data) => {
  return service({
    url: '/uplink/exportAll',
    method: 'post',
    data,
    responseType: 'blob',
  }).then((res) => {
    handleFileError(res, data.fileName)
  })
}

export const deleteUplink = (data) => {
  return service({
    url: '/uplink/delete',
    method: 'delete',
    data
  })
}
