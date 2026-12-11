package security

import (
	"crypto/aes"
	"fmt"
	"math"

	"github.com/luc-lynx/siv/cmac"
	"github.com/sirupsen/logrus"
)

// CreateAesNwkSkey
func CreateAesNwkSkey(appKey [16]byte, appNonce [3]byte, netId [2]byte, devNonce [2]byte) [16]byte {
	var nwkSKey, buf [16]byte

	copy(buf[1:4], appNonce[:])
	copy(buf[4:6], netId[:])
	copy(buf[7:9], devNonce[:])

	if cipher, cipherErr := aes.NewCipher(appKey[:]); cipherErr != nil {
		logrus.Errorf("失败生成SKey，因为%s", cipherErr.Error())
	} else {
		buf[0] = 0x01
		cipher.Encrypt(nwkSKey[:], buf[:])
	}

	return nwkSKey
}

// CreateMic
func CreateMic(data []byte, key [16]byte, dir uint8, addr uint16, fCnt uint8) [2]byte {
	crypted := []byte{0x49, 0x00, 0x00, 0x00, 0x00, dir, byte(addr & 0xFF), byte((addr >> 8) & 0xFF), 0x00, 0x00, fCnt, 0x00, 0x00, 0x00, 0x00, byte(len(data))}
	crypted = append(crypted, data...)
	micByte := cmac.Sum(key[:], crypted)

	return [2]byte{micByte[0], micByte[1]}
}

// AesEncrypt
func AesEncrypt(key [16]byte, dir uint8, addr [4]byte, fCnt [2]byte, payload []byte) ([]byte, error) {
	k := len(payload) / aes.BlockSize
	if len(payload)%aes.BlockSize != 0 {
		k++
	}
	if k > math.MaxUint8 {
		return nil, fmt.Errorf("k value of %d overflows byte", k)
	}
	encrypted := make([]byte, 0, k*16)
	cipher, err := aes.NewCipher(key[:])
	if err != nil {
		return nil, err
	}
	var a [aes.BlockSize]byte
	copy(a[0:4], []byte{0x01, 0x00, 0x00, 0x00, 0x00})
	a[5] = dir
	copy(a[6:10], addr[:])
	copy(a[10:14], []byte{fCnt[0], fCnt[1], 0x00, 0x00})
	var s [aes.BlockSize]byte
	var b [aes.BlockSize]byte
	for i := 0; i < k; i++ {
		copy(b[:], payload[i*aes.BlockSize:])
		a[15] = uint8(i) + 1
		cipher.Encrypt(s[:], a[:])
		for j := 0; j < aes.BlockSize; j++ {
			b[j] = b[j] ^ s[j]
		}
		encrypted = append(encrypted, b[:]...)
	}
	return encrypted[:len(payload)], nil
}

// AesDecrypt
func AesDecrypt(key [16]byte, dir uint8, addr [4]byte, fCnt [2]byte, payload []byte) ([]byte, error) {
	return AesEncrypt(key, dir, addr, fCnt, payload)
}
