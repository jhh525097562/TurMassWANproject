<template>
  <div>
    <div class="gva-table-box">
      <br>
      <el-form ref="modifyPwdForm" :model="pwdModify" :rules="rules" label-width="80px">
        <el-form-item :minlength="6" label="原密码" prop="password" style="width:98%">
          <el-input v-model="pwdModify.password" maxlength="64" show-password />
        </el-form-item>
        <el-form-item :minlength="6" label="新密码" prop="newPassword" style="width:98%">
          <el-input v-model="pwdModify.newPassword" maxlength="64" show-password />
        </el-form-item>
        <el-form-item :minlength="6" label="确认密码" prop="confirmPassword" style="width:98%">
          <el-input v-model="pwdModify.confirmPassword" maxlength="64" show-password />
        </el-form-item>
      </el-form>
      <br>
      <el-button type="primary" style="position:absolute;right:80px;" @click="savePassword">确 定</el-button>
      <br><br>
    </div>
  </div>
</template>

<script>
export default {
  name: 'UserPassword',
}
</script>

<script setup>
import { changePassword } from '@/api/user.js'
import { reactive, ref } from 'vue'
import { ElMessage } from 'element-plus'

const rules = reactive({
  password: [
    { required: true, message: '请输入密码', trigger: 'blur' },
    { min: 6, message: '最少6个字符', trigger: 'blur' },
  ],
  newPassword: [
    { required: true, message: '请输入新密码', trigger: 'blur' },
    { min: 6, message: '最少6个字符', trigger: 'blur' },
  ],
  confirmPassword: [
    { required: true, message: '请输入确认密码', trigger: 'blur' },
    { min: 6, message: '最少6个字符', trigger: 'blur' },
    {
      validator: (rule, value, callback) => {
        if (value !== pwdModify.value.newPassword) {
          callback(new Error('两次密码不一致'))
        } else {
          callback()
        }
      },
      trigger: 'blur',
    },
  ],
})

const modifyPwdForm = ref(null)
const showPassword = ref(false)
const pwdModify = ref({})
const savePassword = async() => {
  modifyPwdForm.value.validate((valid) => {
    if (valid) {
      changePassword({
        password: pwdModify.value.password,
        newPassword: pwdModify.value.newPassword,
      }).then((res) => {
        if (res.code === 0) {
          ElMessage.success('修改密码成功！')
        }
        showPassword.value = false
      })
    } else {
      return false
    }
  })
}

</script>
