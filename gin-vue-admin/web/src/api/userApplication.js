import service from '@/utils/request'

export const updateUserApplication = (data) => {
  return service({
    url: '/user_application/update',
    method: 'put',
    data
  })
}

export const getUserApplicationByUserId = (params) => {
  return service({
    url: '/user_application/get',
    method: 'get',
    params
  })
}
