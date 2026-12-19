pkgname=slov-git
pkgver=r.g
pkgrel=1
pkgdesc="Interslavic programming language transpiling to C/C++ binaries"
arch=('x86_64' 'aarch64')
url="https://github.com/Miedzianyy/slov-aur"
license=('MIT')
depends=('gcc' 'glibc')
makedepends=('git' 'make')
provides=('slov')
conflicts=('slov')
source=("git+$url.git")
sha256sums=('SKIP')

pkgver() {
  cd "$srcdir/slov-aur"
  printf "r%s.g%s" "$(git rev-list --count HEAD)" "$(git rev-parse --short=7 HEAD)"
}

build() {
  cd "$srcdir/slov-aur"
  make
}

package() {
  cd "$srcdir/slov-aur"
  make PREFIX=/usr DESTDIR="$pkgdir" install
  install -Dm644 LICENSE "$pkgdir/usr/share/licenses/$pkgname/LICENSE"
  install -Dm644 README.md "$pkgdir/usr/share/doc/$pkgname/README.md"
}
