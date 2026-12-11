<template>
  <div>
    <el-row :gutter="15" class="system_state">
      <el-col :span="12">
        <el-card v-if="state.gateway" class="card_item" :body-style="{ height: '300px', 'overflow-y': 'scroll' }">
          <template #header>
            <div>网关</div>
          </template>
          <div>
            <el-row :gutter="10">
              <el-col :span="12">WAN网关总数:</el-col>
              <el-col :span="12" v-text="state.gateway.wan_sum" />
            </el-row>
            <el-row :gutter="10">
              <el-col :span="12">上行总帧数:</el-col>
              <el-col :span="12" v-text="state.gateway.uplink_sum" />
            </el-row>
            <el-row :gutter="10">
              <el-col :span="12">下行总帧数:</el-col>
              <el-col :span="12" v-text="state.gateway.downlink_sum" />
            </el-row>
          </div>
        </el-card>
      </el-col>
      <el-col :span="12">
        <el-card v-if="state.gateway&&state.terminal" class="card_item" :body-style="{ height: '300px', 'overflow-y': 'scroll' }">
          <template #header>
            <div>终端</div>
          </template>
          <div>
            <el-row :gutter="10">
              <el-col :span="12">WAN终端总数:</el-col>
              <el-col :span="12" v-text="state.terminal.wan_sum" />
            </el-row>
            <el-row :gutter="10">
              <el-col :span="12">WAN CLASS A终端数:</el-col>
              <el-col :span="12" v-text="state.terminal.wan_class_a_num" />
            </el-row>
            <el-row :gutter="10">
              <el-col :span="12">WAN CLASS C终端数:</el-col>
              <el-col :span="12" v-text="state.terminal.wan_class_c_num" />
            </el-row>
          </div>
        </el-card>
      </el-col>
    </el-row>
    <el-row :gutter="15" class="system_state">
      <el-col :span="12">
        <el-card v-if="state.gateway" class="card_item" :body-style="{ height: '300px', 'overflow-y': 'scroll' }">
          <template #header>
            <div>系统信息</div>
          </template>
          <div>
            <el-row :gutter="10">
              <el-col :span="12">OS:</el-col>
              <el-col :span="12" v-text="state.system.os" />
            </el-row>
            <el-row :gutter="10">
              <el-col :span="12">CPU数:</el-col>
              <el-col :span="12" v-text="state.system.cpu_num" />
            </el-row>
            <el-row :gutter="10">
              <el-col :span="12">CPU占用率:</el-col>
              <el-popover :span="12" v-model="deleteVisible">
                <p>{{state.system.cpu_used_desc}}</p>
                <template #reference>
                   <text style="text-decoration: underline; color: blue">{{state.system.cpu_used}}</text>
                </template>
              </el-popover>
            </el-row>
            <el-row :gutter="10">
              <el-col :span="12">内存容量(GB):</el-col>
              <el-col :span="12" v-text="state.system.mem_total" />
            </el-row>
            <el-row :gutter="10">
              <el-col :span="12">内存已使用容量(GB):</el-col>
              <el-col :span="12" v-text="state.system.mem_used" />
            </el-row>
            <el-row :gutter="10">
              <el-col :span="12">硬盘空间(GB):</el-col>
              <el-col :span="12" v-text="state.system.disk_total" />
            </el-row>
            <el-row :gutter="10">
              <el-col :span="12">硬盘已使用空间(GB):</el-col>
              <el-col :span="12" v-text="state.system.disk_used" />
            </el-row>
            <el-row :gutter="10">
              <el-col :span="12">NS版本:</el-col>
              <el-col :span="12">V1.2</el-col>
            </el-row>
          </div>
        </el-card>
      </el-col>
      <el-col :span="12">
        <el-card v-if="state.gateway&&state.terminal" class="card_item" :body-style="{ height: '300px', 'overflow-y': 'scroll' }">
        </el-card>
      </el-col>
    </el-row>
  </div>
</template>

<script setup>
import { getSystemState } from '@/api/system'
import { onUnmounted, ref } from 'vue'
import { useUserStore } from '@/pinia/modules/user'
// const timer = ref(null)
const state = ref({})
const colors = ref([
  { color: '#5cb87a', percentage: 20 },
  { color: '#e6a23c', percentage: 40 },
  { color: '#f56c6c', percentage: 80 }
])
const userStore = useUserStore()

const reload = async() => {
  const { data } = await getSystemState()
  state.value = data.server
}

reload()
// timer.value = setInterval(() => {
//   reload()
// }, 1000 * 10)

// onUnmounted(() => {
//   clearInterval(timer.value)
//   timer.value = null
// })

</script>

<script>
export default {
  name: 'State',
}
</script>

<style>
.system_state {
  padding: 10px;
}

.card_item {
  height: 362px;
}
</style>
