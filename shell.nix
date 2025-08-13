# shell.nix
{ pkgs ? import <nixpkgs> {} }:

pkgs.mkShell {
  # nativeBuildInputs: ビルドを実行するためにホスト上で必要なツール（コンパイラ、ビルドシステムなど）
  nativeBuildInputs = with pkgs; [
    qtcreator
    cmake
    gcc  # g++も含まれます
    pkg-config # ライブラリ検索のヘルパー
    qt6.qttools # lreleaseなどのツールも提供
  ];

  # buildInputs: ビルドするソフトウェアが依存するライブラリ
  buildInputs = with pkgs; [
    xorg.libX11
    xorg.libXext
    qt6.qtbase
    qt6.qtsvg
    hunspell
    gsettings-desktop-schemas
    gtk3
    gtk4
  ];

    #export XDG_DATA_DIRS=${pkgs.gsettings-desktop-schemas}/share/gsettings-schemas/${pkgs.gsettings-desktop-schemas.name}:${pkgs.gtk4}/share/gsettings-schemas/${pkgs.gtk4.name}:${pkgs.gtk4}/share:${pkgs.glib}/share/glib-2.0/schemas:$XDG_DATA_DIRS

  shellHook=''

      export XDG_DATA_DIRS=${pkgs.gtk3}/share/gsettings-schemas/${pkgs.gtk3.name}:${pkgs.gsettings-desktop-schemas}/share/gsettings-schemas/${pkgs.gsettings-desktop-schemas.name}:${pkgs.gtk4}/share/gsettings-schemas/${pkgs.gtk4.name}:${pkgs.gtk4}/share:${pkgs.glib}/share/glib-2.0/schemas:$XDG_DATA_DIRS

  '';

}
