package security

import (
	"encoding/binary"
)

// 生成网络密钥
func CreateTeaNwkSkey(appKey [16]byte, appNonce [3]byte, netId, devNonce [2]byte) [16]byte {
	nwkSkey := [16]byte{}

	copy(nwkSkey[1:], appNonce[:3])
	copy(nwkSkey[5:], netId[:2])
	copy(nwkSkey[7:], devNonce[:2])
	TeaEncrypt(nwkSkey[:], appKey[:])

	return nwkSkey
}

// TEA加密
func TeaEncrypt(data []byte, key []byte) {
	if len(key) < 16 {
		panic("key 长度不足16字节")
	}
	teaKey := make([]uint32, 4)
	for i := 0; i < 4; i++ {
		teaKey[i] = binary.LittleEndian.Uint32(key[i*4 : (i+1)*4])
	}
	teaNum := len(data) / 8
	for i := 0; i < teaNum; i++ {
		block := data[i*8 : (i+1)*8]
		v := []uint32{
			binary.LittleEndian.Uint32(block[0:4]),
			binary.LittleEndian.Uint32(block[4:8]),
		}
		teaEncryptBlock(v, teaKey)
		binary.LittleEndian.PutUint32(block[0:4], v[0])
		binary.LittleEndian.PutUint32(block[4:8], v[1])
	}
	if len(data)%8 != 0 {
		remainEncrypt(data[teaNum*8:], key)
	}
}

// TEA解密
func TeaDecrypt(data []byte, key []byte) {
	if len(key) < 16 {
		panic("key 长度不足16字节")
	}
	teaKey := make([]uint32, 4)
	for i := 0; i < 4; i++ {
		teaKey[i] = binary.LittleEndian.Uint32(key[i*4 : (i+1)*4])
	}
	teaNum := len(data) / 8
	for i := 0; i < teaNum; i++ {
		block := data[i*8 : (i+1)*8]
		v := []uint32{
			binary.LittleEndian.Uint32(block[0:4]),
			binary.LittleEndian.Uint32(block[4:8]),
		}
		teaDecryptBlock(v, teaKey)
		binary.LittleEndian.PutUint32(block[0:4], v[0])
		binary.LittleEndian.PutUint32(block[4:8], v[1])
	}
	if len(data)%8 != 0 {
		remainDecrypt(data[teaNum*8:], key)
	}
}

// TEA加密一个8字节块
func teaEncryptBlock(v []uint32, k []uint32) {
	var v0, v1 = v[0], v[1]
	var sum uint32 = 0
	const delta uint32 = 0x9E3779B9

	k0, k1, k2, k3 := k[0], k[1], k[2], k[3]

	for i := 0; i < 32; i++ {
		sum += delta
		v0 += ((v1 << 4) + k0) ^ (v1 + sum) ^ ((v1 >> 5) + k1)
		v1 += ((v0 << 4) + k2) ^ (v0 + sum) ^ ((v0 >> 5) + k3)
	}
	v[0], v[1] = v0, v1
}

// TEA解密一个8字节块
func teaDecryptBlock(v []uint32, k []uint32) {
	var v0, v1 = v[0], v[1]
	var sum uint32 = 0xC6EF3720
	const delta uint32 = 0x9E3779B9

	k0, k1, k2, k3 := k[0], k[1], k[2], k[3]

	for i := 0; i < 32; i++ {
		v1 -= ((v0 << 4) + k2) ^ (v0 + sum) ^ ((v0 >> 5) + k3)
		v0 -= ((v1 << 4) + k0) ^ (v1 + sum) ^ ((v1 >> 5) + k1)
		sum -= delta
	}
	v[0], v[1] = v0, v1
}

// 剩余字节加密
func remainEncrypt(data []byte, key []byte) {
	var remainKey [16]byte
	for i := 0; i < 16; i++ {
		remainKey[i] = key[i] + byte((i+1)*i)
	}
	for i := 0; i < len(data); i++ {
		// 防止越界
		k0 := remainKey[(i*2)%16]
		k1 := remainKey[(i*2+1)%16]
		data[i] = data[i] + k0 + k1 + byte(i)
	}
}

// 剩余字节解密
func remainDecrypt(data []byte, key []byte) {
	var remainKey [16]byte
	for i := 0; i < 16; i++ {
		remainKey[i] = key[i] + byte((i+1)*i)
	}
	for i := 0; i < len(data); i++ {
		k0 := remainKey[(i*2)%16]
		k1 := remainKey[(i*2+1)%16]
		data[i] = data[i] - k0 - k1 - byte(i)
	}
}
