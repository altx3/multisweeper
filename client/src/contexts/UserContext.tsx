import { ReactNode } from "react";

import { User } from "../types/typings";
import { UserContext, UserContextType } from "./userContextStore";

interface UserProviderProps {
  user: User;
  setUser: (user: User) => void;
  children: ReactNode;
}

export function UserProvider({ user, setUser, children }: UserProviderProps) {
  const value: UserContextType = { user, setUser };

  return <UserContext.Provider value={value}>{children}</UserContext.Provider>;
}
