.PHONY : debug transfer run config

file_src := $(shell find src -name *.c)
file_objs := $(patsubst src/%.c,objs/%.o,$(file_src))
appname := camera

include_paths := ./include \

library_paths := 

tagmach:= root@192.168.88.10:/home/root/software

I_flag := $(include_paths:%=-I%)
# I_flag := $(foreach item,$(include_paths),-I$(item))

L_flag := $(library_paths:%=-L%)
# L_flag := $(foreach item,$(library_paths),-L$(item))

compile_options := $(I_flag)
link_options :=  $(L_flag) -lpthread

objs/%.o : src/%.c
	@mkdir -p $(dir $@)
	@$(CC) -c $< -o $@ $(compile_options) 

bin/$(appname) : $(file_objs)
	@mkdir -p $(dir $@)
	@$(CC) $^ -o $@ $(link_options)

run : bin/$(appname)
	@./$^

debug :
	@echo $(file_src)
	@echo $(file_objs)
	@echo $(include_paths)

transfer:
	scp bin/$(appname) $(tagmach)

config :
	@./config.sh

clean :
	@rm -rf $(file_objs) bin/$(appname) 
