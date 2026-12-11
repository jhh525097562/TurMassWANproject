<template>
  <div>
    <div class="gva-table-box">
      <br>
      <el-form ref="applicationForm" :model="appForm" label-width="80px">
        <el-form-item label="用户名" style="width:98%" v-if="userStore.userInfo.ID===1">
          <el-select v-model="appForm.user_id" placeholder="请选择" style="width:180px" @change="loadForm">
            <el-option
              v-for="item in user_options "
              :key="item.ID"
              :label="`${item.userName}`"
              :value="item.ID"
            />
          </el-select>
        </el-form-item>
        <el-form-item label="应用类型" prop="mode" style="width:98%" v-if="appForm.user_id!==1">
          <el-select v-model="appForm.mode" placeholder="请选择" style="width:100%">
            <el-option
              v-for="item in mode_options"
              :key=item.value
              :label="`${item.label}`"
              :value=item.value
              @click="appTypeSelect"
            />
          </el-select>
        </el-form-item>
        <el-form-item label="协议" prop="protocol" v-if="appForm.user_id!==1 && appForm.mode==='Standard'" style="width:98%">
          <el-select v-model="appForm.protocol" placeholder="请选择" style="width:100%">
            <el-option
              v-for="item in protocol_options"
              :key=item.value
              :label="`${item.label}`"
              :value=item.value
            />
          </el-select>
        </el-form-item>
        <el-form-item label="IP" prop="ip" v-if="appForm.user_id!==1 && appForm.mode!=='Close'" style="width:98%">
          <el-input v-model="appForm.ip" autocomplete="off" maxlength="128" />
        </el-form-item>
        <el-form-item label="端口" prop="port" v-if="appForm.user_id!==1 && appForm.mode!=='Close'" style="width:98%">
          <el-input v-model.number="appForm.port" autocomplete="off" maxlength="5" />
        </el-form-item>
        <el-form-item label="账号" prop="user_name" v-if="appForm.user_id!==1 && appForm.mode!=='Close' && (appForm.protocol==='MQTT' || appForm.protocol==='MQTTS')" style="width:98%">
          <el-input v-model="appForm.user_name" autocomplete="off" maxlength="32" />
        </el-form-item>
        <el-form-item label="密码" prop="password" v-if="appForm.user_id!==1 && appForm.mode!=='Close' && (appForm.protocol==='MQTT' || appForm.protocol==='MQTTS')" style="width:98%">
          <el-input v-model="appForm.password" autocomplete="off" maxlength="32" show-password />
        </el-form-item>
        <el-form-item label="上行主题" prop="uplink_topic" v-if="appForm.user_id!==1 && (appForm.mode!=='Close' && (appForm.protocol==='MQTT' || appForm.protocol==='MQTTS'))" style="width:98%">
          <el-input v-model="appForm.uplink_topic" autocomplete="off" maxlength="128" />
        </el-form-item>
        <el-form-item label="下行主题" prop="downlink_topic" v-if="appForm.user_id!==1 && appForm.mode!=='Close' && (appForm.protocol==='MQTT' || appForm.protocol==='MQTTS')" style="width:98%">
          <el-input v-model="appForm.downlink_topic" autocomplete="off" maxlength="128" />
        </el-form-item>
      </el-form>
      <br>
      <el-button type="primary" style="position:absolute;right:80px;" @click="saveApp" v-if="appForm.user_id!==1">确 定</el-button>
      <br><br>
    </div>
  </div>
</template>

<script>
export default {
  name: 'UserApplication',
}
</script>

<script setup>
import {
  updateUserApplication,
  getUserApplicationByUserId,
} from '@/api/userApplication'
import { getUserList } from '@/api/user'
import { useUserStore } from '@/pinia/modules/user'
import { ref } from 'vue'
import { ElMessage } from 'element-plus'

const userStore = useUserStore()
const user_options = ref([])
const appForm = ref({
  user_id: userStore.userInfo.ID,
})
const mode_options = ref([
  {
    label: '关闭',
    value: 'Close',
  },
  {
    label: '标准',
    value: 'Standard',
  },
  {
    label: 'MQTT+网关路由',
    value: 'Mqtt_Route',
  },
])

const protocol_options = ref([
  {
    label: 'TCP',
    value: 'TCP',
  },
  {
    label: 'UDP',
    value: 'UDP',
  },
  {
    label: 'MQTT',
    value: 'MQTT',
  },
  {
    label: 'MQTTS',
    value: 'MQTTS',
  },
])

// 查询
const getTableData = async() => {
  if (appForm.value.user_id !== 1) {
    const app = await getUserApplicationByUserId({ user_id: appForm.value.user_id })
    appForm.value = app.data.user_application
  }

  if (userStore.userInfo.ID === 1) {
    const userTable = await getUserList({ page: 1, pageSize: 999 })
    if (userTable.code === 0) {
      user_options.value = userTable.data.list
    }
  }
}

getTableData()

const loadForm = () => {
  getTableData()
}

const appTypeSelect = async() => {
  if (appForm.value.mode === 'Standard') {
    appForm.value.protocol = 'MQTT'
  } else if (appForm.value.mode === 'Mqtt_Route') {
    appForm.value.protocol = 'MQTT'
  }
}

const saveApp = async() => {
  const res = await updateUserApplication(appForm.value)
  if (res.code === 0) {
    ElMessage({
      type: 'success',
      message: '编辑成功',
    })
    getTableData()
  }
}

</script>
