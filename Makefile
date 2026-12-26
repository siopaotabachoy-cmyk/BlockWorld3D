CXX     := arm-none-eabi-g++
ARCH    := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CTRU    := $(DEVKITPRO)/libctru
PORT    := $(DEVKITPRO)/portlibs/3ds
FLAGS   := $(ARCH) -g -O2 -Wall -mword-relocations -ffunction-sections -D__3DS__ \
           -std=gnu++17 -fno-rtti -fno-exceptions -Isource -I$(CTRU)/include -I$(PORT)/include
LIBS    := -L$(PORT)/lib -L$(CTRU)/lib -lcitro2d -lcitro3d -lcurl -lmbedtls -lmbedx509 -lmbedcrypto -lpng -lz -lctru -lm

SOURCES := $(wildcard source/*.cpp)
SHADERS := $(wildcard source/*.v.pica)
OBJS    := $(SOURCES:source/%.cpp=build/%.o) $(SHADERS:source/%.v.pica=build/%.shbin.o) build/cacert.pem.o

all: BlockWorld3D.3dsx ;

build: ; mkdir -p build

build/%.o: source/%.cpp $(wildcard source/*.h) | build ; $(CXX) $(FLAGS) -c $< -o $@

build/%.shbin.o: source/%.v.pica | build ; picasso -o build/$*.shbin $< && bin2s build/$*.shbin > build/$*.s && arm-none-eabi-gcc $(ARCH) -c build/$*.s -o $@

build/cacert.pem.o: /etc/ssl/certs/ca-certificates.crt | build ; cp $< build/cacert.pem && bin2s build/cacert.pem > build/cacert.s && arm-none-eabi-gcc $(ARCH) -c build/cacert.s -o $@

BlockWorld3D.elf: $(OBJS) ; $(CXX) -specs=3dsx.specs $(ARCH) $(OBJS) $(LIBS) -o $@

BlockWorld3D.smdh: ; smdhtool --create "BlockWorld3D" "Voxel sandbox" "Me" $(CTRU)/default_icon.png $@

BlockWorld3D.3dsx: BlockWorld3D.elf BlockWorld3D.smdh ; 3dsxtool $< $@ --smdh=BlockWorld3D.smdh
