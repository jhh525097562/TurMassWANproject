package response

import "github.com/flipped-aurora/gin-vue-admin/server/model/system"

type UserApplicationResponse struct {
	UserApplication system.UserApplication `json:"user_application"`
}
