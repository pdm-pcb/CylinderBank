function(cb_normalize_architecture architecture output)
    string(TOLOWER "${architecture}" normalized)

    if(normalized MATCHES "^(x86_64|x86-64|amd64|x64)$")
        set(normalized "x86-64")
    elseif(normalized MATCHES "^(aarch64|arm64)$")
        set(normalized "arm64")
    endif()

    set(${output} "${normalized}" PARENT_SCOPE)
endfunction()
