#---------------------------------------------------------------------------------
# Clear the implicit built in rules
#---------------------------------------------------------------------------------
.SUFFIXES:
#---------------------------------------------------------------------------------
ifeq ($(strip $(DEVKITPPC)),)
$(error "Please set DEVKITPPC in your environment. export DEVKITPPC=<path to>devkitPPC")
endif

include $(DEVKITPPC)/gamecube_rules
#include $(DEVKITPRO)/libogc2/gamecube_rules

#---------------------------------------------------------------------------------
# TARGET is the name of the output
# BUILD is the directory where object files & intermediate files will be placed
# SOURCES is a list of directories containing source code
# INCLUDES is a list of directories containing extra header files
#---------------------------------------------------------------------------------

#TARGET		:=	$(notdir $(CURDIR))
TARGET		:=	CubedCube
BUILD		:=	bin
SOURCES		:=	source
DATA		:=	data
TEXTURES	:=	textures
INCLUDES	:=  include deps/glm deps/ deps/fmt

#---------------------------------------------------------------------------------
# ImGui integration (set to 0 to disable)
#---------------------------------------------------------------------------------
IMGUI_ENABLED = 1
ifeq ($(IMGUI_ENABLED), 1)
    INCLUDES += deps/ImGuiGX/imgui deps/ImGuiGX
endif

#---------------------------------------------------------------------------------
# options for code generation
#---------------------------------------------------------------------------------

#CFLAGS = -g -O0 -DDEBUG -Wall -Wextra -Wpedantic $(MACHDEP) $(INCLUDE) #debug
#CFLAGS = -O3 -flto -DNDEBUG -s $(MACHDEP) $(INCLUDE)
CFLAGS	= -g -O2 -Wall -Wno-unused-value -Wno-switch -Wno-unused-function $(MACHDEP) $(INCLUDE)
ifeq ($(IMGUI_ENABLED), 1)
    CFLAGS += -DIMGUI_ENABLED 
endif

CXXFLAGS	=	$(CFLAGS) #CXXFLAGS	= -std=c++20 $(CFLAGS)  # Agrega -std=c++20 para C++20

LDFLAGS	=	-g $(MACHDEP) -Wl,-Map,$(notdir $@).map


USE_MAKEFILE_DEFINES = 0

ifeq ($(USE_MAKEFILE_DEFINES), 1)
	CPPFLAGS := -DUSE_MAKEFILE_DEFINES
	CHUNK_RADIUS = 8
    OPTIMIZATION_OCCLUSION = 4
    OPTIMIZATION_BATCHING = Y
    OPTIMIZATION_DISPLAY_LIST = Y
    OPTIMIZATION_STRUCTS = 2
    OPTIMIZATION_MODEL_MATRIX = Y
    OPTIMIZATION_VERTEX_MEMORY = Y
    OPTIMIZATION_NO_LIGHTNING_DATA = Y
    CHUNK_RENDER_MODE = 0
    
    ifdef CHUNK_RADIUS
    	CPPFLAGS += -DCHUNK_RADIUS=$(CHUNK_RADIUS)
    	TARGET 	 := $(addprefix RAD_, $(CHUNK_RADIUS))
    endif
    
    ifdef OPTIMIZATION_OCCLUSION
    	CPPFLAGS += -DOPTIMIZATION_OCCLUSION=$(OPTIMIZATION_OCCLUSION) 
    	TARGET 	 := $(TARGET)-$(addprefix OCC_, $(OPTIMIZATION_OCCLUSION))
    endif
    
    ifeq ($(OPTIMIZATION_BATCHING), Y)
    	CPPFLAGS += -DOPTIMIZATION_BATCHING
    	TARGET := $(TARGET)-$(addprefix BAT_,Y)
    else
    	TARGET := $(TARGET)-$(addprefix BAT_,N)
    endif
    
    ifeq ($(OPTIMIZATION_DISPLAY_LIST), Y)
    	CPPFLAGS += -DOPTIMIZATION_DISPLAY_LIST
    	TARGET := $(TARGET)-$(addprefix LI_,Y)
    else
    	TARGET := $(TARGET)-$(addprefix LI_,N)
    endif
    
    ifdef OPTIMIZATION_STRUCTS
    	CPPFLAGS += -DOPTIMIZATION_STRUCTS=$(OPTIMIZATION_STRUCTS) 
    	TARGET 	 := $(TARGET)-$(addprefix STRUC_, $(OPTIMIZATION_STRUCTS))
    endif
    
    ifeq ($(OPTIMIZATION_MODEL_MATRIX), Y)
    	CPPFLAGS += -DOPTIMIZATION_MODEL_MATRIX
    	TARGET := $(TARGET)-$(addprefix M_,Y)
    else
    	TARGET := $(TARGET)-$(addprefix M_,N)
    endif
    
    ifeq ($(OPTIMIZATION_VERTEX_MEMORY), Y)
    	CPPFLAGS += -DOPTIMIZATION_VERTEX_MEMORY
    	TARGET := $(TARGET)-$(addprefix VTX_,Y)
    else
    	TARGET := $(TARGET)-$(addprefix VTX_,N)
    endif
    
    ifeq ($(OPTIMIZATION_NO_LIGHTNING_DATA), Y)
    	CPPFLAGS += -DOPTIMIZATION_NO_LIGHTNING_DATA
    	TARGET := $(TARGET)-$(addprefix NLD_,Y)
    else
    	TARGET := $(TARGET)-$(addprefix NLD_,N)
    endif
    
    ifdef CHUNK_RENDER_MODE
    	CPPFLAGS += -DCHUNK_RENDER_MODE=$(CHUNK_RENDER_MODE) 
    	TARGET 	 := $(TARGET)-$(addprefix RM_, $(CHUNK_RENDER_MODE))
    endif
endif
       
#$(info $(CPPFLAGS))
$(info $(TARGET))

#---------------------------------------------------------------------------------
# any extra libraries we wish to link with the project
# the order can-be/is critical
#---------------------------------------------------------------------------------
LIBS	:= -lgrrlib -lpngu `$(PREFIX)pkg-config freetype2 libpng libjpeg --libs` -lfat
#LIBS	+= -lmodplay -laesnd
ifeq ($(IMGUI_ENABLED), 1)
    LIBS += -limgui_gcn
endif
LIBS	+= -logc -lm
LIBS    += -lfmt

#---------------------------------------------------------------------------------
# list of directories containing libraries, this must be the top level containing
# include and lib
#---------------------------------------------------------------------------------
LIBDIRS	:= $(PORTLIBS) $(CURDIR)/deps/fmt

#---------------------------------------------------------------------------------
# no real need to edit anything past this point unless you need to add additional
# rules for different file extensions
#---------------------------------------------------------------------------------
ifneq ($(BUILD),$(notdir $(CURDIR)))
#---------------------------------------------------------------------------------

export OUTPUT	:=	$(CURDIR)/$(TARGET)

export VPATH	:=	$(foreach dir,$(SOURCES),$(CURDIR)/$(dir)) \
					$(foreach dir,$(DATA),$(CURDIR)/$(dir)) \
					$(foreach dir,$(TEXTURES),$(CURDIR)/$(dir))

export DEPSDIR	:=	$(CURDIR)/$(BUILD)

#---------------------------------------------------------------------------------
# automatically build a list of object files for our project
#---------------------------------------------------------------------------------
CFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES	:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
sFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.s)))
SFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.S)))
BINFILES	:=	$(foreach dir,$(DATA),$(notdir $(wildcard $(dir)/*.*)))
SCFFILES	:=	$(foreach dir,$(TEXTURES),$(notdir $(wildcard $(dir)/*.scf)))
TPLFILES	:=	$(SCFFILES:.scf=.tpl)

#---------------------------------------------------------------------------------
# use CXX for linking C++ projects, CC for standard C
#---------------------------------------------------------------------------------
ifeq ($(strip $(CPPFILES)),)
	export LD	:=	$(CC)
else
	export LD	:=	$(CXX)
endif

export OFILES_BIN	:=	$(addsuffix .o,$(BINFILES)) $(addsuffix .o,$(TPLFILES))
export OFILES_SOURCES := $(CPPFILES:.cpp=.o) $(CFILES:.c=.o) $(sFILES:.s=.o) $(SFILES:.S=.o)
export OFILES := $(OFILES_BIN) $(OFILES_SOURCES)

export HFILES := $(addsuffix .h,$(subst .,_,$(BINFILES))) $(addsuffix .h,$(subst .,_,$(TPLFILES)))

#---------------------------------------------------------------------------------
# build a list of include paths
#---------------------------------------------------------------------------------
export INCLUDE	:=	$(foreach dir,$(INCLUDES), -iquote $(CURDIR)/$(dir)) \
					$(foreach dir,$(LIBDIRS),-I$(dir)/include) \
					-I$(CURDIR)/$(BUILD) \
					-I$(LIBOGC_INC) \
					-I$(CURDIR)/include \
					-I$(CURDIR)/deps \
					-I$(CURDIR)/deps/glm #for deps

#---------------------------------------------------------------------------------
# build a list of library paths
#---------------------------------------------------------------------------------
export LIBPATHS	:= -L$(LIBOGC_LIB) $(foreach dir,$(LIBDIRS),-L$(dir)/lib) -L$(CURDIR)/deps/ImGuiGX

export OUTPUT	:=	$(CURDIR)/$(TARGET)
.PHONY: $(BUILD) clean

#---------------------------------------------------------------------------------
$(BUILD):
	@[ -d $@ ] || mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

#---------------------------------------------------------------------------------
clean:
	@echo clean ...
	@rm -fr $(BUILD) $(OUTPUT).elf $(OUTPUT).dol

#---------------------------------------------------------------------------------
clean_build:
	@echo clean ...
	@rm -fr $(BUILD) $(OUTPUT).elf

#---------------------------------------------------------------------------------
run:
	wiiload $(TARGET).dol


#---------------------------------------------------------------------------------
else

DEPENDS	:=	$(OFILES:.o=.d)

#---------------------------------------------------------------------------------
# main targets
#---------------------------------------------------------------------------------
$(OUTPUT).dol: $(OUTPUT).elf
$(OUTPUT).elf: $(OFILES)

$(OFILES_SOURCES) : $(HFILES)

#---------------------------------------------------------------------------------
# This rule links in binary data with the .tpl extension
#---------------------------------------------------------------------------------
%.tpl.o	:	%.tpl
#---------------------------------------------------------------------------------
	@echo $(notdir $<)
	$(bin2o)

#---------------------------------------------------------------------------------
# This rule links in binary data with the .ttf extension
#---------------------------------------------------------------------------------
%.ttf.o	:	%.ttf
#---------------------------------------------------------------------------------
	@echo $(notdir $<)
	$(bin2o)

#---------------------------------------------------------------------------------
# This rule links in binary data with the .jpg extension
#---------------------------------------------------------------------------------
%.jpg.o	:	%.jpg
#---------------------------------------------------------------------------------
	@echo $(notdir $<)
	$(bin2o)

#---------------------------------------------------------------------------------
# This rule links in binary data with the .png extension
#---------------------------------------------------------------------------------
%.png.o	:	%.png
#---------------------------------------------------------------------------------
	@echo $(notdir $<)
	$(bin2o)

-include $(DEPENDS)

#---------------------------------------------------------------------------------
endif
#---------------------------------------------------------------------------------
